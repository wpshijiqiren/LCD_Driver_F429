#include "cn_reader/font/cn_font.h"

/*
 * GB2312 码位 -> 字库下标: O(1), 不用二分查找.
 *   hi 0xA1~0xF7(87 区), lo 0xA1~0xFE(94 位)
 *   idx = (hi - 0xA1) * 94 + (lo - 0xA1)
 */
uint16_t cn_font_index_of_gbk(uint8_t hi, uint8_t lo)
{
    if (hi < 0xA1 || hi > 0xF7 || lo < 0xA1 || lo > 0xFE)
    {
        return CN_IDX_INVALID;
    }
    return (uint16_t)(((uint16_t)hi - 0xA1) * 94u + ((uint16_t)lo - 0xA1));
}

const uint8_t *cn_font_get_by_index(uint16_t idx)
{
    if (idx < CN_GB2312_TABLE_SIZE)
    {
        return g_cn_font_gb2312[idx];
    }
    if (idx >= CN_IDX_EXTRA_BASE &&
        (uint16_t)(idx - CN_IDX_EXTRA_BASE) < g_cn_font_extra_count)
    {
        return g_cn_font_extra[idx - CN_IDX_EXTRA_BASE];
    }
    return 0;   /* 无效索引: 渲染层留空白, 不越界 */
}

const uint8_t *cn_font_get_gbk(uint8_t hi, uint8_t lo)
{
    uint16_t idx = cn_font_index_of_gbk(hi, lo);
    if (idx == CN_IDX_INVALID)
    {
        return 0;
    }
    return g_cn_font_gb2312[idx];
}
