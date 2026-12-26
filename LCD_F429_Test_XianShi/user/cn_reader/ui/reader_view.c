#include "cn_reader/ui/reader_view.h"
#include "cn_reader/ui/reader_input.h"
#include "cn_reader/ui/cn_render.h"
#include "cn_reader/text/cn_text.h"
#include "cn_reader/text/article_luoshenfu.h"
#include "cn_reader/font/cn_font.h"
#include "lcd_driver/lcd_driver.h"

#define VIEW_HEADER_H        36
#define VIEW_FOOTER_H        28
#define VIEW_TOP_PAD         40
#define VIEW_LINE_STEP       (CN_FONT_H + 6)     /* 字高 24 + 行距 6 */
#define VIEW_SIDE_PAD        12
#define VIEW_BAR_W           4

static cn_text_layout_t s_layout;
static cn_line_t        s_lines[CN_TEXT_MAX_LINES];
static const uint16_t  *s_tokens;
static uint16_t         s_screen_w, s_screen_h;
static uint16_t         s_content_x, s_content_y, s_content_w, s_content_h;
static uint16_t         s_view_lines;
static uint16_t         s_top_line, s_max_top;
static uint32_t         s_hold_start;
static uint8_t          s_holding;

static void draw_header(void)
{
    cn_render_fill(0, 0, s_screen_w, VIEW_HEADER_H, BLUE);
    /* 标题 "洛神赋" 走和正文完全一样的点阵渲染路径 */
    cn_render_draw_tokens(VIEW_SIDE_PAD, 6, (uint16_t)(CN_FONT_W * 3 + 8),
                          g_article_luoshenfu_title,
                          (uint16_t)(g_article_luoshenfu_title_len - 1),
                          0, WHITE, BLUE);
    cn_render_fill(0, VIEW_HEADER_H, s_screen_w, 2, GRAY);
}

static void draw_progress_bar(void)
{
    uint16_t x = (uint16_t)(s_screen_w - VIEW_BAR_W - 2);
    uint16_t thumb_h, thumb_y, range;

    cn_render_fill(x, s_content_y, VIEW_BAR_W, s_content_h, LGRAY);

    if (s_layout.line_count <= s_view_lines)
    {
        thumb_h = s_content_h;
        thumb_y = s_content_y;
    }
    else
    {
        thumb_h = (uint16_t)((uint32_t)s_content_h * s_view_lines / s_layout.line_count);
        if (thumb_h < 8)
        {
            thumb_h = 8;
        }
        range = (uint16_t)(s_content_h - thumb_h);
        thumb_y = (uint16_t)(s_content_y +
                   (s_max_top ? (uint32_t)range * s_top_line / s_max_top : 0));
    }
    cn_render_fill(x, thumb_y, VIEW_BAR_W, thumb_h, BLUE);
}

static void draw_footer(void)
{
    uint16_t y = (uint16_t)(s_screen_h - VIEW_FOOTER_H);
    cn_render_fill(0, y, s_screen_w, VIEW_FOOTER_H, LGRAY);
    /* 当前行 / 总行数, 复用既有 ASCII 数字显示, 不占中文字库 */
    lcd_show_num(8, (uint16_t)(y + 6), (uint32_t)(s_top_line + 1), 4, 16, BLACK);
    lcd_show_num(80, (uint16_t)(y + 6), (uint32_t)s_layout.line_count, 4, 16, BLACK);
}

static void redraw(void)
{
    uint16_t i, y;
    const cn_line_t *ln;

    cn_render_fill(0, s_content_y, s_screen_w, s_content_h, WHITE);

    for (i = 0; i < s_view_lines; i++)
    {
        ln = cn_text_line(&s_layout, (uint16_t)(s_top_line + i));
        y  = (uint16_t)(s_content_y + (uint16_t)(i * VIEW_LINE_STEP));
        if (ln != 0)
        {
            cn_render_draw_tokens(s_content_x, y, s_content_w,
                                  s_tokens + ln->start, ln->len,
                                  ln->indent, BLACK, WHITE);
        }
    }

    draw_progress_bar();
    draw_footer();
}

void reader_view_init(void)
{
    uint16_t total;

    s_screen_w = lcddev.width;
    s_screen_h = lcddev.height;
    if (s_screen_w > CN_RENDER_MAX_W)
    {
        s_screen_w = CN_RENDER_MAX_W;
    }
    if (s_screen_h < VIEW_TOP_PAD + VIEW_FOOTER_H + VIEW_LINE_STEP)
    {
        s_screen_h = VIEW_TOP_PAD + VIEW_FOOTER_H + VIEW_LINE_STEP;
    }

    s_content_x = VIEW_SIDE_PAD;
    s_content_y = VIEW_TOP_PAD;
    s_content_w = (uint16_t)(s_screen_w - VIEW_SIDE_PAD * 2 - VIEW_BAR_W - 4);
    s_content_h = (uint16_t)(s_screen_h - VIEW_TOP_PAD - VIEW_FOOTER_H);
    s_view_lines = (uint16_t)(s_content_h / VIEW_LINE_STEP);
    if (s_view_lines == 0)
    {
        s_view_lines = 1;
    }

    s_tokens = g_article_luoshenfu;
    cn_text_layout_init(&s_layout,
                        g_article_luoshenfu, g_article_luoshenfu_len,
                        g_article_luoshenfu_punct, g_article_luoshenfu_punct_len,
                        s_lines, CN_TEXT_MAX_LINES);
    total = cn_text_layout_do(&s_layout, s_content_w, CN_FONT_W);
    s_max_top = (total > s_view_lines) ? (uint16_t)(total - s_view_lines) : 0;

    s_top_line  = 0;
    s_hold_start = 0;
    s_holding   = 0;

    lcd_clear(WHITE);
    draw_header();
    redraw();
}

void reader_view_task(uint32_t tick_ms)
{
    int8_t d;

    if (s_holding)                         /* 文末停留, 之后回到开头循环 */
    {
        if ((uint32_t)(tick_ms - s_hold_start) >= CN_INPUT_END_HOLD_MS)
        {
            s_holding = 0;
            s_top_line = 0;
            reader_input_init(tick_ms);   /* 回卷后重新起算, 先完整停留一拍 */
            redraw();
        }
        return;
    }

    d = reader_input_poll(tick_ms);
    if (d == 0)
    {
        return;
    }

    if (d > 0)
    {
        if (s_top_line < s_max_top)
        {
            s_top_line = (uint16_t)(s_top_line + (uint16_t)d);
            if (s_top_line > s_max_top)
            {
                s_top_line = s_max_top;
            }
            redraw();
        }
        else
        {
            s_holding = 1;
            s_hold_start = tick_ms;
        }
    }
    else if (s_top_line > 0)
    {
        s_top_line = (uint16_t)(s_top_line - (uint16_t)(-d));
        redraw();
    }
}

uint16_t reader_view_total_lines(void)
{
    return s_layout.line_count;
}

uint16_t reader_view_top_line(void)
{
    return s_top_line;
}
