#ifndef __ARTICLE_LUOSHENFU_H
#define __ARTICLE_LUOSHENFU_H

#include <stdint.h>

/* 《洛神赋》正文: glyph 索引流 + 排版控制码 (见 cn_text.h) */
extern const uint16_t g_article_luoshenfu[];
extern const uint16_t g_article_luoshenfu_len;

/* 标题 "洛神赋" (末尾带 CN_TOK_END) */
extern const uint16_t g_article_luoshenfu_title[];
extern const uint16_t g_article_luoshenfu_title_len;

/* 文中出现过的「禁止行首」标点索引表, 供排版禁则使用 */
extern const uint16_t g_article_luoshenfu_punct[];
extern const uint16_t g_article_luoshenfu_punct_len;

#endif
