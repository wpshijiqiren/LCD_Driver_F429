#include "cn_reader/ui/cn_render.h"
#include "cn_reader/font/cn_font.h"
#include "cn_reader/text/cn_text.h"
#include "lcd_driver/lcd_driver.h"

/*
 * 只缓存「一行」像素, 不是整屏 framebuffer.
 * MCU 屏(8080/FMC)没有图层, 逐行用 lcd_color_fill 批量灌 GRAM:
 * 比 lcd_draw_point 逐点快一个量级, 也不会把 192KB SRAM 吃光.
 */
static uint16_t s_line_buf[CN_RENDER_MAX_W * CN_FONT_H];

void cn_render_draw_tokens(uint16_t x, uint16_t y, uint16_t width,
                           const uint16_t *tokens, uint16_t count,
                           uint8_t indent, uint16_t fg, uint16_t bg)
{
    uint16_t w = width;
    uint32_t i;
    uint16_t n = 0, row, col, x0, tok;
    const uint8_t *dot;

    if (w > CN_RENDER_MAX_W)
    {
        w = CN_RENDER_MAX_W;
    }
    if (w == 0 || tokens == 0)
    {
        return;
    }

    for (i = 0; i < (uint32_t)w * CN_FONT_H; i++)
    {
        s_line_buf[i] = bg;
    }

    for (i = 0; i < count; i++)
    {
        tok = tokens[i];
        if (tok == CN_TOK_PARA || tok == CN_TOK_BREAK || tok == CN_TOK_END)
        {
            continue;
        }

        x0 = (uint16_t)((uint16_t)(indent + n) * CN_FONT_W);
        n++;
        if ((uint32_t)x0 + CN_FONT_W > w)
        {
            break;                       /* 超出内容区, 后面的字不画 */
        }

        dot = cn_font_get_by_index(tok);
        if (dot == 0)
        {
            continue;                    /* 缺字留空白, 不越界 */
        }

        for (row = 0; row < CN_FONT_H; row++)
        {
            for (col = 0; col < CN_FONT_W; col++)
            {
                if (dot[row * (CN_FONT_W / 8) + (col >> 3)] & (0x80 >> (col & 7)))
                {
                    s_line_buf[(uint32_t)row * w + x0 + col] = fg;
                }
            }
        }
    }

    lcd_color_fill(x, y, (uint16_t)(x + w - 1),
                   (uint16_t)(y + CN_FONT_H - 1), s_line_buf);
}

void cn_render_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0 || h == 0)
    {
        return;
    }
    lcd_fill(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1), color);
}
