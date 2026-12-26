#include "anim_ui/gfx/anim_gfx.h"
#include "anim_ui/wave/anim_wave.h"
#include "lcd_driver/lcd_driver.h"

/* 12 色调色板: 全部走 ANIM_RGB565, 不占用 lcd_driver.h 的全局画笔色 */
const uint16_t g_anim_palette[ANIM_PALETTE_SIZE] =
{
    ANIM_RGB565(255,  70,  70),     /* 0  珊瑚红 */
    ANIM_RGB565(255, 160,  32),     /* 1  橙     */
    ANIM_RGB565(255, 232,  64),     /* 2  亮黄   */
    ANIM_RGB565(160, 255,  80),     /* 3  黄绿   */
    ANIM_RGB565( 48, 240, 160),     /* 4  薄荷   */
    ANIM_RGB565( 48, 208, 255),     /* 5  天蓝   */
    ANIM_RGB565( 96, 128, 255),     /* 6  蓝紫   */
    ANIM_RGB565(192,  96, 255),     /* 7  紫     */
    ANIM_RGB565(255,  96, 200),     /* 8  品红   */
    ANIM_RGB565(255,  96, 128),     /* 9  粉     */
    ANIM_RGB565( 64, 255, 224),     /* 10 青     */
    ANIM_RGB565(200, 255,  64)      /* 11 柠檬   */
};

void anim_gfx_init(void)
{
    /* 刻意不设置 g_back_color: 所有文本都用 lcd_show_char(mode=1) 叠加模式,
       既不依赖也不污染 lcd_driver 的全局画笔/背景色 */
}

uint16_t anim_gfx_color(uint16_t i)
{
    return g_anim_palette[i % ANIM_PALETTE_SIZE];
}

void anim_gfx_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0 || h == 0)
    {
        return;
    }
    lcd_fill(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1), color);
}

void anim_gfx_frame(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w < 2 || h < 2)
    {
        return;
    }
    lcd_draw_rectangle(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1), color);
}

void anim_gfx_text(uint16_t x, uint16_t y, uint8_t size, const char *s, uint16_t color)
{
    uint16_t cx = x;
    if (s == 0)
    {
        return;
    }
    while (*s >= ' ' && *s <= '~')
    {
        lcd_show_char(cx, y, *s, size, 1, color);   /* mode=1: 只画前景, 不填背景 */
        cx = (uint16_t)(cx + (uint16_t)(size / 2));
        s++;
    }
}

void anim_gfx_num(uint16_t x, uint16_t y, uint8_t size, uint32_t num,
                  uint8_t len, uint8_t zero_pad, uint16_t color)
{
    char buf[12];
    uint8_t i;
    if (len > 11)
    {
        len = 11;
    }
    if (len == 0)
    {
        return;
    }
    for (i = 0; i < len; i++)
    {
        buf[len - 1 - i] = (char)('0' + (char)(num % 10u));
        num /= 10u;
    }
    buf[len] = '\0';
    if (!zero_pad)
    {
        for (i = 0; i < (uint8_t)(len - 1); i++)
        {
            if (buf[i] == '0')
            {
                buf[i] = ' ';
            }
            else
            {
                break;
            }
        }
    }
    anim_gfx_text(x, y, size, buf, color);
}

void anim_gfx_colorbar(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t shift)
{
    uint16_t seg, i, bx, bw;
    if (w < 16 || h == 0)
    {
        return;
    }
    seg = (uint16_t)(w / 16u);
    for (i = 0; i < 16u; i++)
    {
        bx = (uint16_t)(x + (uint16_t)(i * seg));
        bw = (i == 15u) ? (uint16_t)(w - (uint16_t)(15u * seg)) : seg;
        anim_gfx_rect(bx, y, bw, h, anim_gfx_color((uint16_t)(i + shift)));
    }
}

void anim_gfx_bars(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                   uint16_t phase, uint16_t bg)
{
    uint16_t i, n = 16, gap = 3, bw, bx, bh, by;
    int16_t  v;

    anim_gfx_rect(x, y, w, h, bg);
    if (w < 40 || h < 20)
    {
        return;
    }
    bw = (uint16_t)((w - (uint16_t)(gap * (n + 1))) / n);
    if (bw < 2)
    {
        bw = 2;
    }

    for (i = 0; i < n; i++)
    {
        v  = anim_wave_q7((uint16_t)(phase + (uint16_t)(i * 13u)));
        bh = (uint16_t)((uint32_t)(v + 128) * (uint16_t)(h - 6) / 255u);
        if (bh < 3)
        {
            bh = 3;
        }
        bx = (uint16_t)(x + gap + (uint16_t)(i * (bw + gap)));
        by = (uint16_t)(y + h - 2 - bh);
        anim_gfx_rect(bx, by, bw, bh, anim_gfx_color((uint16_t)(i + phase / 16u)));
    }
    anim_gfx_frame(x, y, w, h, ANIM_GRID);
}

void anim_gfx_breath(uint16_t cx, uint16_t cy, uint16_t r_max, uint16_t phase)
{
    uint16_t i, r, step, box_x, box_w;
    int16_t  v;

    if (r_max < 5 || cx <= (uint16_t)(r_max + 2) || cy <= (uint16_t)(r_max + 2))
    {
        return;
    }
    step  = (uint16_t)(2 * r_max + 6);
    box_x = (uint16_t)(cx - r_max - 2);
    box_w = (uint16_t)(2 * step + 2 * r_max + 8);

    /* 先擦上一帧的残影, 再画 3 个呼吸圆 */
    anim_gfx_rect(box_x, (uint16_t)(cy - r_max - 2), box_w,
                  (uint16_t)(2 * r_max + 4), ANIM_PANEL);
    for (i = 0; i < 3u; i++)
    {
        v = anim_wave_q7((uint16_t)(phase + (uint16_t)(i * 85u)));
        /* 保底 4px: 相位落在波谷时圆也不会消失 */
        r = (uint16_t)(4u + (uint32_t)(v + 128) * (uint16_t)(r_max - 4u) / 255u);
        lcd_fill_circle((uint16_t)(cx + (uint16_t)(i * step)), cy, r,
                        anim_gfx_color((uint16_t)(i * 3u + 1u)));
    }
}
