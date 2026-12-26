#ifndef __ANIM_CLOCK_H
#define __ANIM_CLOCK_H

#include <stdint.h>

typedef struct
{
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  min;
    uint8_t  sec;
    uint8_t  weekday;    /* 0=Sun 1=Mon ... 6=Sat */
} anim_datetime_t;

void                  anim_clock_init(void);
void                  anim_clock_task(uint32_t tick_ms);
const anim_datetime_t *anim_clock_now(void);
void                  anim_clock_set(uint16_t y, uint8_t mo, uint8_t d,
                                     uint8_t h, uint8_t mi, uint8_t s);
uint32_t              anim_clock_uptime_s(void);
uint8_t               anim_clock_days_in_month(uint16_t y, uint8_t m);
uint8_t               anim_clock_calc_weekday(uint16_t y, uint8_t m, uint8_t d);
const char           *anim_clock_weekday_str(void);    /* "SUN"..."SAT" */

#endif
