#ifndef __CN_FONT_H
#define __CN_FONT_H

#include <stdint.h>

/* 24x24 点阵: 逐行式 / 阴码 / MSB first / 每行 3 字节, 共 72 字节 */
#define CN_FONT_W                 24
#define CN_FONT_H                 24
#define CN_FONT_DOT_BYTES         ((CN_FONT_W / 8) * CN_FONT_H)

/* GB2312 全表: 0xA1~0xF7 区 x 0xA1~0xFE 位 = 87 x 94 = 8178 个码位 */
#define CN_GB2312_TABLE_SIZE      8178

#define CN_IDX_EXTRA_BASE         0x8000   /* 文中超出 GB2312 的生僻字 */
#define CN_IDX_INVALID            0xFFFE

/* 由 tools/gen_cn_font.py 生成, 全部是 const, 落在内部 Flash(.rodata) */
extern const uint8_t  g_cn_font_gb2312[CN_GB2312_TABLE_SIZE][CN_FONT_DOT_BYTES];
extern const uint8_t  g_cn_font_extra[][CN_FONT_DOT_BYTES];
extern const uint16_t g_cn_font_extra_ucs2[];
extern const uint16_t g_cn_font_extra_count;

uint16_t        cn_font_index_of_gbk(uint8_t hi, uint8_t lo);
const uint8_t  *cn_font_get_by_index(uint16_t idx);
const uint8_t  *cn_font_get_gbk(uint8_t hi, uint8_t lo);

#endif
