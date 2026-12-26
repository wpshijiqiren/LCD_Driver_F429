#ifndef __ANIM_WAVE_H
#define __ANIM_WAVE_H

#include <stdint.h>

void    anim_wave_init(void);
/* 在 (x,y,w,h) 区域内清背景 + 画网格 + 画 3 条流动正弦曲线 */
void    anim_wave_draw(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                       uint16_t phase, uint16_t bg);
int16_t anim_wave_q7(uint16_t idx);       /* 查表值 -127..127, 自检用 */

#endif
