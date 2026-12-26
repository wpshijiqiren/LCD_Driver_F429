#ifndef __ANIM_UI_H
#define __ANIM_UI_H

#include <stdint.h>

/* 动画仪表盘对外入口. 不依赖 cn_reader / 不依赖 RTC 外设 / 不依赖浮点库 */
#define ANIM_FRAME_MS          15       /* 帧周期 ms (保留用户调快后的值) */
#define ANIM_WAVE_PERCENT      45       /* 波形区占屏高百分比, 保证绘制区 >=40% */

void anim_ui_init(void);
void anim_ui_task(void);                /* 主循环里周期调用, 非阻塞 */

/* 布局自检/调参用 */
uint16_t anim_ui_wave_height(void);     /* 波形曲线绘制区实际像素高度 */
uint16_t anim_ui_screen_height(void);

/* 校时接口: 可接串口/按键, 不调用则用 __DATE__/__TIME__ 编译时刻起步 */
void anim_ui_set_datetime(uint16_t year, uint8_t month, uint8_t day,
                          uint8_t hour, uint8_t min, uint8_t sec);

#endif
