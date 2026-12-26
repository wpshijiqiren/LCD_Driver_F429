#ifndef __CN_TEXT_H
#define __CN_TEXT_H

#include <stdint.h>

/* token 流控制码 (0xFFF0~0xFFFF 与 glyph 索引不冲突) */
#define CN_TOK_PARA               0xFFF1  /* 段落开始: 段首缩进两字 */
#define CN_TOK_BREAK              0xFFF2  /* 段落结束: 强制换行 */
#define CN_TOK_END                0xFFFF  /* 文章结束 */

#define CN_TEXT_MAX_LINES         512
#define CN_TEXT_PARA_INDENT       2

typedef struct
{
    uint16_t start;    /* 本行第一个 glyph 在 token 流中的下标 */
    uint16_t len;      /* 本行 glyph 个数 */
    uint8_t  indent;   /* 段首缩进字数(仅段落首行) */
} cn_line_t;

typedef struct
{
    const uint16_t *tokens;
    uint16_t token_len;
    const uint16_t *punct;      /* 禁则标点索引表 */
    uint16_t punct_len;
    cn_line_t      *lines;      /* 行表缓冲(调用方提供) */
    uint16_t max_lines;
    uint16_t line_count;
    uint16_t chars_per_line;
} cn_text_layout_t;

void            cn_text_layout_init(cn_text_layout_t *lay,
                                    const uint16_t *tokens, uint16_t token_len,
                                    const uint16_t *punct, uint16_t punct_len,
                                    cn_line_t *lines, uint16_t max_lines);
/* 按内容区宽度重新排版, 返回总行数 */
uint16_t        cn_text_layout_do(cn_text_layout_t *lay,
                                  uint16_t content_width_px, uint16_t glyph_w);
uint16_t        cn_text_line_count(const cn_text_layout_t *lay);
const cn_line_t *cn_text_line(const cn_text_layout_t *lay, uint16_t i);

#endif
