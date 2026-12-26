#include "cn_reader/text/cn_text.h"

/* 把当前累积的一行写入行表; 空行直接丢弃(避免段间出现空白行) */
static void flush_line(cn_text_layout_t *l, uint16_t start, uint16_t len, uint8_t indent)
{
    cn_line_t *p;
    if (len == 0 || l->line_count >= l->max_lines)
    {
        return;
    }
    p = &l->lines[l->line_count++];
    p->start  = start;
    p->len    = len;
    p->indent = indent;
}

static uint8_t is_no_line_start(const cn_text_layout_t *l, uint16_t tok)
{
    uint16_t i;
    for (i = 0; i < l->punct_len; i++)
    {
        if (l->punct[i] == tok)
        {
            return 1;
        }
    }
    return 0;
}

void cn_text_layout_init(cn_text_layout_t *lay,
                         const uint16_t *tokens, uint16_t token_len,
                         const uint16_t *punct, uint16_t punct_len,
                         cn_line_t *lines, uint16_t max_lines)
{
    lay->tokens          = tokens;
    lay->token_len       = token_len;
    lay->punct           = punct;
    lay->punct_len       = punct_len;
    lay->lines           = lines;
    lay->max_lines       = max_lines;
    lay->line_count      = 0;
    lay->chars_per_line  = 1;
}

uint16_t cn_text_layout_do(cn_text_layout_t *l, uint16_t content_width_px, uint16_t glyph_w)
{
    uint16_t i, t;
    uint16_t cur_start = 0, cur_len = 0, last_glyph_i = 0;
    uint8_t  indent = 0;
    uint8_t  just_backed = 0;

    l->line_count = 0;
    if (glyph_w == 0 || content_width_px <= glyph_w)
    {
        return 0;
    }

    /* 预留 1 字宽给「标点禁则」时挂在行末的标点, 防止超出内容区 */
    l->chars_per_line = (uint16_t)((content_width_px - glyph_w) / glyph_w);
    if (l->chars_per_line < 2)
    {
        l->chars_per_line = 2;
    }

    for (i = 0; i < l->token_len; i++)
    {
        t = l->tokens[i];
        if (t == CN_TOK_END)
        {
            break;
        }

        if (t == CN_TOK_PARA)                 /* 新段落: 先收尾, 下一行缩进 2 字 */
        {
            if (cur_len)
            {
                flush_line(l, cur_start, cur_len, indent);
                cur_len = 0;
            }
            indent = CN_TEXT_PARA_INDENT;
            just_backed = 0;
            continue;
        }
        if (t == CN_TOK_BREAK)                /* 段落结束: 收尾, 续行不缩进 */
        {
            if (cur_len)
            {
                flush_line(l, cur_start, cur_len, indent);
                cur_len = 0;
            }
            indent = 0;
            just_backed = 0;
            continue;
        }

        /* 本行已满 -> 换行 */
        if (cur_len > 0 && (uint16_t)(cur_len + indent) >= l->chars_per_line)
        {
            /* 标点禁则: 行首不能是 ，。？！； 等, 把最后一个字挪到下一行 */
            if (!just_backed && is_no_line_start(l, t))
            {
                flush_line(l, cur_start, (uint16_t)(cur_len - 1), indent);
                cur_start = last_glyph_i;
                cur_len   = 2;   /* 被挪下来的字 + 当前标点 */
                indent    = 0;
                last_glyph_i = i;
                just_backed = 1;
                continue;
            }

            flush_line(l, cur_start, cur_len, indent);
            cur_len = 0;
            indent  = 0;
        }

        if (cur_len == 0)
        {
            cur_start = i;
        }
        cur_len++;
        last_glyph_i = i;
        just_backed = 0;
    }

    if (cur_len)
    {
        flush_line(l, cur_start, cur_len, indent);
    }
    return l->line_count;
}

uint16_t cn_text_line_count(const cn_text_layout_t *lay)
{
    return lay->line_count;
}

const cn_line_t *cn_text_line(const cn_text_layout_t *lay, uint16_t i)
{
    if (i >= lay->line_count)
    {
        return 0;
    }
    return &lay->lines[i];
}
