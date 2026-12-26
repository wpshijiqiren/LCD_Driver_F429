#include "anim_ui/anim_ui.h"
#include "anim_ui/clock/anim_clock.h"
#include "anim_ui/wave/anim_wave.h"
#include "anim_ui/gfx/anim_gfx.h"
#include "lcd_driver/lcd_driver.h"

extern uint32_t HAL_GetTick(void);

/*
 * 两档自适应布局 (关键: 3.2 寸 ILI9341 竖屏只有 240x320)
 *
 * 旧版固定 44+132+56=232px 头部/时钟/底栏, 320 高只剩 88px,
 * 波形绘制区仅 22px、频谱区 14px 被代码跳过 -> 波形看起来极小.
 *
 * 新版: 波形区固定占屏高 ANIM_WAVE_PERCENT(45%), 绘制区 = wave_h-6 >=40%;
 *       小屏启用 compact 档, 时间 32->24px、日期 24->16px、边距 12->6.
 */
typedef struct
{
    uint16_t w, h;
    uint8_t  compact;
    uint8_t  pad, bar_h;
    uint8_t  label_size, time_size, date_size;
    uint16_t header_h, clock_h, foot_h;
    uint16_t clock_y, wave_y, bars_y, foot_y;
    uint16_t wave_h, bars_h;
    uint16_t wave_draw_h, bars_draw_h;
    uint16_t rp_x, rp_y, rp_w, rp_h, rp_r, rp_cx, rp_cy;
} anim_layout_t;

static anim_layout_t s_lay;
static uint32_t      s_last_frame;
static uint16_t      s_phase;
static uint32_t      s_frame;
static uint8_t       s_last_sec;

static void draw_header(void)
{
    const char *title = s_lay.compact ? "F429 COLOR DASH" : "STM32F429  COLORFUL DASHBOARD";
    uint16_t ty = s_lay.compact ? 6u : 18u;

    anim_gfx_rect(0, 0, s_lay.w, s_lay.header_h, ANIM_PANEL);
    anim_gfx_text(s_lay.pad, ty, s_lay.label_size, title, anim_gfx_color(2));
}

static void draw_clock_panel(void)
{
    const anim_datetime_t *dt = anim_clock_now();
    uint16_t y0 = s_lay.clock_y;
    uint16_t x  = s_lay.pad;
    uint16_t cw = (uint16_t)(s_lay.time_size / 2u);   /* 数字/冒号字符宽 */
    uint16_t dw = (uint16_t)(s_lay.date_size / 2u);
    uint16_t ty, dy, px;

    anim_gfx_rect(0, y0, s_lay.w, s_lay.clock_h, ANIM_BG);

    if (!s_lay.compact)
    {
        anim_gfx_text(x, (uint16_t)(y0 + 8), s_lay.label_size,
                      "REAL-TIME CLOCK / SW RTC", anim_gfx_color(3));
    }

    /* 时分秒: 全部偏移按字号算, 换字号不会错位 */
    ty = (uint16_t)(y0 + (s_lay.compact ? 6u : 30u));
    px = x;
    anim_gfx_num(px, ty, s_lay.time_size, dt->hour, 2, 1, anim_gfx_color(0));
    px = (uint16_t)(px + 2u * cw);
    anim_gfx_text(px, ty, s_lay.time_size, ":", anim_gfx_color(2));
    px = (uint16_t)(px + cw);
    anim_gfx_num(px, ty, s_lay.time_size, dt->min, 2, 1, anim_gfx_color(4));
    px = (uint16_t)(px + 2u * cw);
    anim_gfx_text(px, ty, s_lay.time_size, ":", anim_gfx_color(2));
    px = (uint16_t)(px + cw);
    anim_gfx_num(px, ty, s_lay.time_size, dt->sec, 2, 1, anim_gfx_color(8));

    /* 日期 + 星期 */
    dy = (uint16_t)(ty + s_lay.time_size + (s_lay.compact ? 2u : 8u));
    px = x;
    anim_gfx_num(px, dy, s_lay.date_size, dt->year, 4, 1, anim_gfx_color(5));
    px = (uint16_t)(px + 4u * dw);
    anim_gfx_text(px, dy, s_lay.date_size, "-", anim_gfx_color(2));
    px = (uint16_t)(px + dw);
    anim_gfx_num(px, dy, s_lay.date_size, dt->month, 2, 1, anim_gfx_color(3));
    px = (uint16_t)(px + 2u * dw);
    anim_gfx_text(px, dy, s_lay.date_size, "-", anim_gfx_color(2));
    px = (uint16_t)(px + dw);
    anim_gfx_num(px, dy, s_lay.date_size, dt->day, 2, 1, anim_gfx_color(1));
    px = (uint16_t)(px + 3u * dw);
    anim_gfx_text(px, dy, s_lay.date_size, anim_clock_weekday_str(), anim_gfx_color(9));

    /* 呼吸灯小面板: 背景色与 anim_gfx_breath 的擦除色一致 */
    if (s_lay.rp_x > 0u)
    {
        anim_gfx_rect(s_lay.rp_x, s_lay.rp_y, s_lay.rp_w, s_lay.rp_h, ANIM_PANEL);
        anim_gfx_frame(s_lay.rp_x, s_lay.rp_y, s_lay.rp_w, s_lay.rp_h, ANIM_GRID);
    }
}

static void draw_footer(void)
{
    uint16_t y = s_lay.foot_y;
    uint16_t ux;
    uint32_t up = anim_clock_uptime_s();

    anim_gfx_rect(0, y, s_lay.w, s_lay.foot_h, ANIM_PANEL);
    if (s_lay.compact)
    {
        anim_gfx_text(s_lay.pad, (uint16_t)(y + 5), 12, "F429 180M  FRAME", anim_gfx_color(2));
        anim_gfx_num((uint16_t)(s_lay.pad + 102), (uint16_t)(y + 5), 12,
                     s_frame, 5, 1, anim_gfx_color(5));
        return;
    }

    anim_gfx_text(s_lay.pad, (uint16_t)(y + 8), 16,
                  "STM32F429  180MHz  LIVE", anim_gfx_color(2));
    anim_gfx_text(s_lay.pad, (uint16_t)(y + 28), 16, "FRAME", ANIM_TEXT_DIM);
    anim_gfx_num((uint16_t)(s_lay.pad + 48), (uint16_t)(y + 28), 16,
                 s_frame, 5, 1, anim_gfx_color(5));
    anim_gfx_text((uint16_t)(s_lay.pad + 100), (uint16_t)(y + 28), 16, "UP", ANIM_TEXT_DIM);

    ux = (uint16_t)(s_lay.pad + 124);
    anim_gfx_num(ux, (uint16_t)(y + 28), 16, (uint32_t)(up / 3600u) % 100u, 2, 1, anim_gfx_color(4));
    ux = (uint16_t)(ux + 16);
    anim_gfx_text(ux, (uint16_t)(y + 28), 16, ":", anim_gfx_color(2));
    ux = (uint16_t)(ux + 8);
    anim_gfx_num(ux, (uint16_t)(y + 28), 16, (uint32_t)(up / 60u) % 60u, 2, 1, anim_gfx_color(4));
    ux = (uint16_t)(ux + 16);
    anim_gfx_text(ux, (uint16_t)(y + 28), 16, ":", anim_gfx_color(2));
    ux = (uint16_t)(ux + 8);
    anim_gfx_num(ux, (uint16_t)(y + 28), 16, up % 60u, 2, 1, anim_gfx_color(4));
}

static void render_frame(void)
{
    const anim_datetime_t *dt;
    uint16_t wx, wy, ww, wh;
    uint16_t bx, by, bw, bh;
    uint16_t lw;
    const char *lab_wave = s_lay.compact ? "SINE 3CH" : "SINE WAVE / 3CH";
    const char *lab_bars = s_lay.compact ? "SPEC 16B" : "SPECTRUM / 16 BAND";

    s_frame++;
    s_phase = (uint16_t)((s_phase + 3u) & 255u);

    anim_gfx_colorbar(0, 0, s_lay.w, s_lay.bar_h, (uint16_t)(s_frame / 2u));

    dt = anim_clock_now();
    if (dt->sec != s_last_sec)
    {
        s_last_sec = dt->sec;
        draw_clock_panel();
    }
    if (s_lay.rp_x > 0u)
    {
        anim_gfx_breath(s_lay.rp_cx, s_lay.rp_cy, s_lay.rp_r, s_phase);
    }

    /* 波形区: 整块都给曲线(上下各留 3px), 标签叠在左上角当图例 */
    wx = s_lay.pad;
    wy = (uint16_t)(s_lay.wave_y + 3);
    ww = (uint16_t)(s_lay.w - 2u * s_lay.pad);
    wh = s_lay.wave_draw_h;
    anim_wave_draw(wx, wy, ww, wh, s_phase, ANIM_PANEL);
    lw = s_lay.compact ? 54u : 126u;
    anim_gfx_rect((uint16_t)(wx + 2), (uint16_t)(wy + 2), lw,
                  (uint16_t)(s_lay.label_size + 4), ANIM_PANEL);
    anim_gfx_text((uint16_t)(wx + 4), (uint16_t)(wy + 3), s_lay.label_size,
                  lab_wave, anim_gfx_color(2));

    /* 频谱区 */
    bx = s_lay.pad;
    by = (uint16_t)(s_lay.bars_y + 3);
    bw = ww;
    bh = s_lay.bars_draw_h;
    anim_gfx_bars(bx, by, bw, bh, s_phase, ANIM_PANEL);
    lw = s_lay.compact ? 54u : 150u;
    anim_gfx_rect((uint16_t)(bx + 2), (uint16_t)(by + 2), lw,
                  (uint16_t)(s_lay.label_size + 4), ANIM_PANEL);
    anim_gfx_text((uint16_t)(bx + 4), (uint16_t)(by + 3), s_lay.label_size,
                  lab_bars, anim_gfx_color(5));

    draw_footer();
}

static void layout_calc(void)
{
    uint32_t fixed;
    int32_t  left;

    s_lay.w = lcddev.width;
    s_lay.h = lcddev.height;
    if (s_lay.w > 800u)
    {
        s_lay.w = 800u;
    }
    s_lay.compact = (uint8_t)((s_lay.w < 400u) || (s_lay.h < 400u));

    if (s_lay.compact)              /* 3.2 寸 240x320 / 320x480 */
    {
        s_lay.pad = 6;   s_lay.bar_h = 4;
        s_lay.header_h = 20; s_lay.clock_h = 56; s_lay.foot_h = 22;
        s_lay.label_size = 12; s_lay.time_size = 24; s_lay.date_size = 16;
        s_lay.rp_w = 60; s_lay.rp_h = 24; s_lay.rp_r = 6;
        s_lay.rp_x = (uint16_t)(s_lay.w - s_lay.rp_w - s_lay.pad);
        s_lay.rp_y = (uint16_t)(s_lay.header_h + 26);
        s_lay.rp_cx = (uint16_t)(s_lay.rp_x + 10);
        s_lay.rp_cy = (uint16_t)(s_lay.rp_y + 12);
    }
    else                            /* 4.3/7 寸 480x800 / 800x480 */
    {
        s_lay.pad = 12;  s_lay.bar_h = 8;
        s_lay.header_h = 40; s_lay.clock_h = 108; s_lay.foot_h = 44;
        s_lay.label_size = 16; s_lay.time_size = 32; s_lay.date_size = 24;
        s_lay.rp_w = 116; s_lay.rp_h = 84; s_lay.rp_r = 14;
        s_lay.rp_x = (uint16_t)(s_lay.w - 128);
        s_lay.rp_y = (uint16_t)(s_lay.header_h + 24);
        s_lay.rp_cx = (uint16_t)(s_lay.w - 106);
        s_lay.rp_cy = (uint16_t)(s_lay.header_h + 66);
    }
    if (s_lay.w < 200u || s_lay.rp_x < s_lay.pad)
    {
        s_lay.rp_x = 0;            /* 极窄屏: 不画呼吸灯 */
    }

    s_lay.clock_y = s_lay.header_h;
    s_lay.wave_y  = (uint16_t)(s_lay.header_h + s_lay.clock_h);

    fixed = (uint32_t)s_lay.header_h + s_lay.clock_h + s_lay.foot_h;
    s_lay.wave_h = (uint16_t)((uint32_t)s_lay.h * ANIM_WAVE_PERCENT / 100u);
    left = (int32_t)s_lay.h - (int32_t)fixed - (int32_t)s_lay.wave_h;
    if (left < 24)                 /* 兜底: 仍保证波形 >=40% 屏高 */
    {
        s_lay.wave_h = (uint16_t)((uint32_t)s_lay.h * 40u / 100u);
        left = (int32_t)s_lay.h - (int32_t)fixed - (int32_t)s_lay.wave_h;
        if (left < 8)
        {
            left = 8;
        }
    }
    s_lay.bars_h = (uint16_t)left;
    s_lay.bars_y = (uint16_t)(s_lay.wave_y + s_lay.wave_h);
    s_lay.foot_y = (uint16_t)(s_lay.bars_y + s_lay.bars_h);

    s_lay.wave_draw_h = (s_lay.wave_h > 6u) ? (uint16_t)(s_lay.wave_h - 6u) : 1u;
    s_lay.bars_draw_h = (s_lay.bars_h > 6u) ? (uint16_t)(s_lay.bars_h - 6u) : 1u;
}

void anim_ui_init(void)
{
    uint32_t now;

    layout_calc();
    s_phase    = 0;
    s_frame    = 0;
    s_last_sec = 0xFF;

    anim_clock_init();
    anim_wave_init();
    anim_gfx_init();

    now = HAL_GetTick();
    s_last_frame = now;

    lcd_clear(ANIM_BG);
    draw_header();
    anim_gfx_colorbar(0, 0, s_lay.w, s_lay.bar_h, 0);
    render_frame();          /* 上电立刻有完整画面 */
}

void anim_ui_task(void)
{
    uint32_t now = HAL_GetTick();
    anim_clock_task(now);
    if ((uint32_t)(now - s_last_frame) >= ANIM_FRAME_MS)
    {
        s_last_frame = now;
        render_frame();
    }
}

uint16_t anim_ui_wave_height(void)
{
    return s_lay.wave_draw_h;
}

uint16_t anim_ui_screen_height(void)
{
    return s_lay.h;
}

void anim_ui_set_datetime(uint16_t year, uint8_t month, uint8_t day,
                          uint8_t hour, uint8_t min, uint8_t sec)
{
    anim_clock_set(year, month, day, hour, min, sec);
    s_last_sec = 0xFF;
}
