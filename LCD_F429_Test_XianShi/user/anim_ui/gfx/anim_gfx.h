#ifndef __ANIM_GFX_H
#define __ANIM_GFX_H

#include <stdint.h>

/* RGB888 -> RGB565 */
#define ANIM_RGB565(r, g, b)   ((uint16_t)((((uint16_t)(r) & 0xF8u) << 8) | \
                                           (((uint16_t)(g) & 0xFCu) << 3) | \
                                           (((uint16_t)(b) & 0xF8u) >> 3)))

#define ANIM_BG                ANIM_RGB565(10, 10, 22)
#define ANIM_PANEL             ANIM_RGB565(20, 20, 40)
#define ANIM_GRID              ANIM_RGB565(38, 38, 66)
#define ANIM_TEXT_DIM          ANIM_RGB565(120, 128, 160)

#define ANIM_PALETTE_SIZE      12

extern const uint16_t g_anim_palette[ANIM_PALETTE_SIZE];

void     anim_gfx_init(void);
uint16_t anim_gfx_color(uint16_t i);
void     anim_gfx_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void     anim_gfx_frame(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/* 叠加模式文本/数字: 不依赖 g_back_color, 不污染全局状态 */
void     anim_gfx_text(uint16_t x, uint16_t y, uint8_t size, const char *s, uint16_t color);
void     anim_gfx_num(uint16_t x, uint16_t y, uint8_t size, uint32_t num,
                      uint8_t len, uint8_t zero_pad, uint16_t color);

/* 动态装饰 */
void     anim_gfx_colorbar(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t shift);
void     anim_gfx_bars(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                       uint16_t phase, uint16_t bg);
void     anim_gfx_breath(uint16_t cx, uint16_t cy, uint16_t r_max, uint16_t phase);

#endif
