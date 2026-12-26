#ifndef __READER_INPUT_H
#define __READER_INPUT_H

#include <stdint.h>

/*
 * 输入抽象层: 只输出「滚动多少行」.
 * 一期 = 方案 A 自动匀速上滚; 以后换按键/串口/触摸滑动,
 * 只改 reader_input.c, 上层 view / render / text 一行都不用动.
 */
#define CN_INPUT_AUTO_PERIOD_MS   260      /* 每 260ms 前进 1 行 */
#define CN_INPUT_END_HOLD_MS      2000     /* 到文末停留 2s 后回到开头 */

void   reader_input_init(uint32_t tick_ms);
void   reader_input_set_period(uint16_t ms);
int8_t reader_input_poll(uint32_t tick_ms);  /* >0 向下, <0 向上, 0 无事件 */

#endif
