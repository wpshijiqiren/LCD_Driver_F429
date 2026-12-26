#include "cn_reader/ui/reader_input.h"

/*
 * 方案 A: 自动匀速上滚.
 * 用 (now - last) 无符号差值, HAL_GetTick 溢出回绕也不会卡死.
 * 换输入源(按键/串口/电容触摸)时只改本文件, poll() 的返回值语义不变.
 */
static uint32_t s_last_tick;
static uint16_t s_period = CN_INPUT_AUTO_PERIOD_MS;

void reader_input_init(uint32_t tick_ms)
{
    s_last_tick = tick_ms;
}

void reader_input_set_period(uint16_t ms)
{
    if (ms != 0)
    {
        s_period = ms;
    }
}

int8_t reader_input_poll(uint32_t tick_ms)
{
    if ((uint32_t)(tick_ms - s_last_tick) >= (uint32_t)s_period)
    {
        s_last_tick = tick_ms;
        return 1;
    }
    return 0;
}
