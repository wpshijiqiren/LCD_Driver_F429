#ifndef __CN_RENDER_H
#define __CN_RENDER_H

#include <stdint.h>

/* 单行像素缓冲最大宽度. 800 x 24 x 2B = 38.4KB SRAM (未用整屏 framebuffer) */
#define CN_RENDER_MAX_W           800

/* 把一段 token 画到 (x,y) 起始的一行, 一次 lcd_color_fill 灌入 GRAM */
void cn_render_draw_tokens(uint16_t x, uint16_t y, uint16_t width,
                           const uint16_t *tokens, uint16_t count,
                           uint8_t indent, uint16_t fg, uint16_t bg);

/* 纯色矩形(转调既有 lcd_fill) */
void cn_render_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

#endif
