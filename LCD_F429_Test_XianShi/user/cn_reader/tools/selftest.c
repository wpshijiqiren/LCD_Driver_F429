/*
 * PC 端自检 (gcc), 不加入 Keil 工程.
 * 在 tools/ 下执行:
 *   gcc -std=c99 -Wall -Wextra -O1 -I stubs -I ../.. \
 *       ../reader_app.c ../font/cn_font.c ../font/cn_font_data.c \
 *       ../text/cn_text.c ../text/article_luoshenfu.c \
 *       ../ui/cn_render.c ../ui/reader_input.c ../ui/reader_view.c \
 *       selftest.c -o selftest.exe && ./selftest.exe
 * 作用: 没有 armcc 的机器上验证字库索引/排版/行缓冲渲染/自动滚动全链路.
 */
#include <stdio.h>
#include <stdint.h>

#include "cn_reader/reader_app.h"
#include "cn_reader/ui/reader_view.h"
#include "cn_reader/ui/reader_input.h"
#include "cn_reader/text/cn_text.h"
#include "cn_reader/text/article_luoshenfu.h"
#include "cn_reader/font/cn_font.h"
#include "lcd_driver/lcd_driver.h"

_lcd_dev lcddev = { 480, 800, 0x9341, 0, 0x2C, 0x2A, 0x2B };

static uint32_t g_tick;
static uint32_t g_fill_calls;
static uint32_t g_black_pixels;
static uint32_t g_bad_window;
static uint16_t g_fb[800][800];

uint32_t HAL_GetTick(void) { return g_tick; }

void lcd_clear(uint16_t color)
{
    (void)color;
}

void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color)
{
    (void)sx; (void)sy; (void)ex; (void)ey; (void)color;
    if (ex >= lcddev.width || ey >= lcddev.height) g_bad_window++;
}

void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint16_t color)
{
    (void)x; (void)y; (void)num; (void)len; (void)size; (void)color;
}

void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color)
{
    uint16_t w = (uint16_t)(ex - sx + 1);
    uint16_t h = (uint16_t)(ey - sy + 1);
    uint16_t i, j;
    g_fill_calls++;
    if (ex >= lcddev.width || ey >= lcddev.height || color == 0)
    {
        g_bad_window++;
        return;
    }
    for (i = 0; i < h; i++)
    {
        for (j = 0; j < w; j++)
        {
            uint16_t px = color[(uint32_t)i * w + j];
            g_fb[sy + i][sx + j] = px;
            if (px == BLACK) g_black_pixels++;
        }
    }
}

#define CHECK(cond, msg) do {                                   \
    if (!(cond)) { printf("[FAIL] %s\n", msg); fails++; }      \
    else          { printf("[ ok ] %s\n", msg); }              \
} while (0)

int main(void)
{
    int fails = 0;
    uint16_t idx, i, total, top0;
    const uint8_t *dot;
    uint32_t nonzero = 0;

    printf("=== cn_reader selftest (gcc host build) ===\n");

    /* 1. GB2312 索引换算: '洛' = 0xC2E5 */
    idx = cn_font_index_of_gbk(0xC2, 0xE5);
    CHECK(idx == 3170, "GB2312 index of '洛' == 3170");
    dot = cn_font_get_by_index(idx);
    CHECK(dot != 0, "glyph pointer valid");
    for (i = 0; i < CN_FONT_DOT_BYTES; i++) if (dot[i]) nonzero++;
    CHECK(nonzero > 10, "glyph bitmap non-empty");
    CHECK(cn_font_get_by_index(CN_IDX_INVALID) == 0, "invalid index returns NULL safely");
    CHECK(cn_font_get_by_index(CN_IDX_EXTRA_BASE) != 0, "extra glyph table reachable");
    CHECK(cn_font_index_of_gbk(0x00, 0x00) == CN_IDX_INVALID, "bad GBK code rejected");

    /* 2. 排版 */
    cn_reader_init();
    total = reader_view_total_lines();
    printf("       total_lines=%u (480x800, 24px font)\n", total);
    CHECK(total > 20 && total < CN_TEXT_MAX_LINES, "layout produced sane line count");

    /* 3. 渲染确实把黑色像素写进了 GRAM */
    CHECK(g_fill_calls > 0, "lcd_color_fill called");
    CHECK(g_black_pixels > 500, "CJK pixels actually rendered");
    CHECK(g_bad_window == 0, "no out-of-screen GRAM window");

    /* 4. 自动滚动 (方案 A) */
    top0 = reader_view_top_line();
    g_tick += CN_INPUT_AUTO_PERIOD_MS;
    cn_reader_task();
    CHECK(reader_view_top_line() == (uint16_t)(top0 + 1), "auto scroll advances 1 line");
    cn_reader_task();
    CHECK(reader_view_top_line() == (uint16_t)(top0 + 1), "no scroll before period elapsed");

    /* 5. 跑到文末后自动回卷(检查过程中确实发生过回卷) */
    {
        uint16_t wrapped = 0;
        for (i = 0; i < (uint16_t)(total + 10); i++)
        {
            g_tick += CN_INPUT_AUTO_PERIOD_MS;
            cn_reader_task();
            if (i > 0 && reader_view_top_line() == 0) wrapped = 1;
        }
        CHECK(wrapped, "wraps back to top at end of article");
    }
    CHECK(g_bad_window == 0, "still no out-of-screen window after full scroll");

    printf("=== %s (fails=%d, fills=%u, black_px=%u) ===\n",
           fails ? "FAILED" : "PASSED", fails, g_fill_calls, g_black_pixels);
    return fails ? 1 : 0;
}
