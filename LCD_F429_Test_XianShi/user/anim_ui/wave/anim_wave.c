#include "anim_ui/wave/anim_wave.h"
#include "anim_ui/wave/anim_sin_table.h"
#include "anim_ui/gfx/anim_gfx.h"
#include "lcd_driver/lcd_driver.h"

/* 相位查表, 索引自动回绕 0..255; 无浮点、无 math.h、无运行时初始化 */
int16_t anim_wave_q7(uint16_t idx)
{
    return (int16_t)g_anim_sin_q7[idx & (ANIM_SIN_TABLE_SIZE - 1u)];
}

void anim_wave_init(void)
{
    /* 表是 Flash 中的 const, 无需初始化 */
}

static void draw_grid(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t i;
    for (i = 1; i < 4u; i++)
    {
        lcd_draw_hline(x, (uint16_t)(y + (uint16_t)(h * i / 4u)), w, ANIM_GRID);
    }
    for (i = 1; i < 8u; i++)
    {
        uint16_t gx = (uint16_t)(x + (uint16_t)(w * i / 8u));
        lcd_draw_line(gx, y, gx, (uint16_t)(y + h - 1), ANIM_GRID);
    }
}

/*
 * 一条流动正弦: y = mid - amp * sin(2*pi*freq*x/w + phase)
 * x 每 3 像素采样一次, 相邻点用直线连接, 曲线看起来是连续的.
 */
static void draw_curve(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                       uint16_t phase, uint8_t freq, int16_t amp, uint16_t color)
{
    uint16_t px, py, prev_x = 0, prev_y = 0, mid;
    uint16_t step = 3;
    uint8_t  first = 1;
    uint32_t idx32;
    int32_t  yy;

    if (w < 8 || h < 8 || amp < 1)
    {
        return;
    }
    mid = (uint16_t)(y + h / 2u);

    for (px = 0; px < w; px = (uint16_t)(px + step))
    {
        idx32 = (uint32_t)px * (uint32_t)freq * 256u / (uint32_t)w;
        yy = (int32_t)mid - ((int32_t)anim_wave_q7((uint16_t)(idx32 + phase)) * amp / 127);
        if (yy < (int32_t)y)
        {
            yy = (int32_t)y;
        }
        if (yy > (int32_t)(y + h - 1))
        {
            yy = (int32_t)(y + h - 1);
        }
        py = (uint16_t)yy;

        if (!first)
        {
            lcd_draw_line(prev_x, prev_y, (uint16_t)(x + px), py, color);
        }
        prev_x = (uint16_t)(x + px);
        prev_y = py;
        first = 0;
    }
}

void anim_wave_draw(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                    uint16_t phase, uint16_t bg)
{
    int16_t amp;

    if (w < 16 || h < 16)
    {
        return;
    }
    anim_gfx_rect(x, y, w, h, bg);
    draw_grid(x, y, w, h);

    amp = (int16_t)(h / 3u);
    draw_curve(x, y, w, h, phase, 1u, amp, anim_gfx_color(0));                 /* 红 */
    draw_curve(x, y, w, h, (uint16_t)(phase + 64u), 2u,
               (int16_t)(amp * 3 / 4), anim_gfx_color(5));                     /* 天蓝 */
    draw_curve(x, y, w, h, (uint16_t)(256u - phase + 128u), 3u,
               (int16_t)(amp / 2), anim_gfx_color(8));                         /* 品红 */

    anim_gfx_frame(x, y, w, h, ANIM_GRID);
}
