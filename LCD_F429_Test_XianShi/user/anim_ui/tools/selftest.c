/*
 * PC 端自检 (gcc), 不加入 Keil 工程.
 * 在 tools/ 下执行:
 *   gcc -std=c99 -Wall -Wextra -O1 -I stubs -I ../.. \
 *       ../anim_ui.c ../clock/anim_clock.c ../wave/anim_wave.c ../gfx/anim_gfx.c \
 *       selftest.c -o selftest.exe && ./selftest.exe
 * 覆盖: 编译时刻解析 / 日历星期闰年 / 跨年进位 / Q7 正弦表 /
 *       调色板 / 帧调度 / 校时 / 多分辨率 GRAM 窗口不越界.
 */
#include <stdio.h>
#include <stdint.h>

#include "anim_ui/anim_ui.h"
#include "anim_ui/clock/anim_clock.h"
#include "anim_ui/wave/anim_wave.h"
#include "anim_ui/gfx/anim_gfx.h"
#include "lcd_driver/lcd_driver.h"

_lcd_dev lcddev = { 240, 320, 0x9341, 0, 0x2C, 0x2A, 0x2B };   /* 3.2 寸 ILI9341 竖屏 */

static uint32_t g_tick;
static uint32_t g_draw_calls;
static uint32_t g_bad_window;

uint32_t HAL_GetTick(void) { return g_tick; }

static void check_xy(uint16_t x, uint16_t y)
{
    if (x >= lcddev.width || y >= lcddev.height) g_bad_window++;
}

void lcd_clear(uint16_t color) { (void)color; g_draw_calls++; }

void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color)
{
    (void)color;
    g_draw_calls++;
    check_xy(sx, sy);
    check_xy(ex, ey);
    if (ex < sx || ey < sy) g_bad_window++;
}

void lcd_draw_rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    (void)color;
    g_draw_calls++;
    check_xy(x1, y1);
    check_xy(x2, y2);
}

void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color)
{
    (void)color;
    g_draw_calls++;
    check_xy(x, y);
    if (len == 0 || (uint32_t)x + len - 1u >= lcddev.width) g_bad_window++;
}

void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    (void)color;
    g_draw_calls++;
    check_xy(x1, y1);
    check_xy(x2, y2);
}

void lcd_fill_circle(uint16_t x, uint16_t y, uint16_t r, uint16_t color)
{
    (void)color;
    g_draw_calls++;
    check_xy(x, y);
    if ((uint32_t)x < r || (uint32_t)y < r ||
        (uint32_t)x + r >= lcddev.width || (uint32_t)y + r >= lcddev.height)
    {
        g_bad_window++;
    }
}

void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint16_t color)
{
    (void)chr; (void)mode; (void)color;
    g_draw_calls++;
    check_xy(x, y);
    if (size != 12 && size != 16 && size != 24 && size != 32) g_bad_window++;
    if ((uint32_t)x + size / 2u > lcddev.width ||
        (uint32_t)y + size > lcddev.height) g_bad_window++;
}

#define CHECK(cond, msg) do {                                   \
    if (!(cond)) { printf("[FAIL] %s\n", msg); fails++; }      \
    else          { printf("[ ok ] %s\n", msg); }              \
} while (0)

int main(void)
{
    int fails = 0;
    const anim_datetime_t *dt;
    uint16_t i;
    int16_t v, vmin = 127, vmax = -127;
    uint32_t calls0;
    uint8_t distinct = 0;

    printf("=== anim_ui selftest (gcc host build) ===\n");

    /* 1. 编译时刻解析 (__DATE__ / __TIME__) */
    dt = (const anim_datetime_t *)0;
    anim_clock_init();
    dt = anim_clock_now();
    printf("       compile time = %04u-%02u-%02u %02u:%02u:%02u (%s)\n",
           dt->year, dt->month, dt->day, dt->hour, dt->min, dt->sec,
           anim_clock_weekday_str());
    CHECK(dt->year >= 2020 && dt->year <= 2100, "compile year parsed");
    CHECK(dt->month >= 1 && dt->month <= 12, "compile month parsed");
    CHECK(dt->day >= 1 && dt->day <= 31, "compile day parsed");
    CHECK(dt->hour < 24 && dt->min < 60 && dt->sec < 60, "compile HH:MM:SS parsed");

    /* 2. 闰年 / 星期 */
    CHECK(anim_clock_days_in_month(2024, 2) == 29, "2024 Feb = 29 (leap)");
    CHECK(anim_clock_days_in_month(2023, 2) == 28, "2023 Feb = 28");
    CHECK(anim_clock_days_in_month(2000, 2) == 29, "2000 Feb = 29 (400y rule)");
    CHECK(anim_clock_days_in_month(1900, 2) == 28, "1900 Feb = 28 (100y rule)");
    CHECK(anim_clock_calc_weekday(2026, 11, 28) == 6, "2026-11-28 is Saturday");
    CHECK(anim_clock_calc_weekday(2024, 2, 29) == 4, "2024-02-29 is Thursday");

    /* 3. 秒进位 / 跨日 / 跨年 */
    anim_clock_set(2026, 12, 31, 23, 59, 59);
    g_tick += 1000;
    anim_clock_task(g_tick);
    dt = anim_clock_now();
    CHECK(dt->year == 2027 && dt->month == 1 && dt->day == 1 &&
          dt->hour == 0 && dt->min == 0 && dt->sec == 0, "rolls over to 2027-01-01 00:00:00");
    CHECK(dt->weekday == anim_clock_calc_weekday(2027, 1, 1), "weekday advances on rollover");

    /* 4. Q7 正弦表 */
    CHECK(anim_wave_q7(0) == 0, "sin(0) == 0");
    CHECK(anim_wave_q7(64) >= 126, "sin(pi/2) ~ +127");
    CHECK(anim_wave_q7(192) <= -126, "sin(3pi/2) ~ -127");
    for (i = 0; i < 256; i++)
    {
        v = anim_wave_q7(i);
        if (v < vmin) vmin = v;
        if (v > vmax) vmax = v;
    }
    CHECK(vmin >= -127 && vmax <= 127, "Q7 table within -127..127");

    /* 5. 调色板 */
    for (i = 0; i < ANIM_PALETTE_SIZE; i++)
    {
        uint16_t j;
        uint8_t same = 0;
        if (g_anim_palette[i] == 0) same = 1;
        for (j = 0; j < i; j++)
        {
            if (g_anim_palette[j] == g_anim_palette[i]) same = 1;
        }
        if (!same) distinct++;
    }
    CHECK(distinct == ANIM_PALETTE_SIZE, "12 distinct non-black palette colors");

    /* 6. 首帧绘制 + 波形占比 >=40% (3.2 寸 240x320 竖屏) */
    g_tick = 0;
    anim_ui_init();
    printf("       wave draw height = %u / %u px (%u%%)\n",
           anim_ui_wave_height(), anim_ui_screen_height(),
           (unsigned)(anim_ui_wave_height() * 100u / anim_ui_screen_height()));
    CHECK(g_draw_calls > 100, "first frame drawn (header/clock/wave/bars/footer)");
    CHECK(anim_ui_wave_height() * 100u / anim_ui_screen_height() >= 40u,
          "sine wave occupies >=40% of screen height");
    CHECK(g_bad_window == 0, "no out-of-screen GRAM window @240x320");

    /* 7. 帧调度: 40ms 节流 */
    calls0 = g_draw_calls;
    g_tick += (ANIM_FRAME_MS > 2) ? (ANIM_FRAME_MS - 2) : 1;
    anim_ui_task();
    CHECK(g_draw_calls == calls0, "no redraw before ANIM_FRAME_MS");
    g_tick += 3;
    anim_ui_task();
    CHECK(g_draw_calls > calls0, "redraw after frame period elapsed");

    /* 8. 校时接口 */
    anim_ui_set_datetime(2030, 6, 15, 9, 30, 0);
    dt = anim_clock_now();
    CHECK(dt->year == 2030 && dt->month == 6 && dt->day == 15 &&
          dt->hour == 9 && dt->min == 30, "set_datetime() takes effect");
    g_tick += 40;
    anim_ui_task();
    CHECK(g_bad_window == 0, "still in bounds after set_datetime");

    /* 9. 多分辨率自适应: 波形占比 >=40% 且 GRAM 不越界 */
    {
        static const uint16_t res[4][2] =
        {
            { 240, 320 }, { 320, 480 }, { 480, 800 }, { 800, 480 }
        };
        uint8_t  k;
        uint8_t  all_ok = 1;
        uint32_t bad0 = g_bad_window;
        for (k = 0; k < 4u; k++)
        {
            lcddev.width  = res[k][0];
            lcddev.height = res[k][1];
            g_tick += ANIM_FRAME_MS;
            anim_ui_init();
            anim_ui_task();
            if (anim_ui_wave_height() * 100u / anim_ui_screen_height() < 40u ||
                g_bad_window != bad0)
            {
                all_ok = 0;
            }
        }
        CHECK(all_ok, "wave >=40% & in-bounds @240x320/320x480/480x800/800x480");
    }

    printf("=== %s (fails=%d, draws=%u, bad_windows=%u) ===\n",
           fails ? "FAILED" : "PASSED", fails, g_draw_calls, g_bad_window);
    return fails ? 1 : 0;
}
