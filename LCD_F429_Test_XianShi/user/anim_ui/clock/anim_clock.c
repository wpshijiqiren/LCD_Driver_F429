#include "anim_ui/clock/anim_clock.h"

extern uint32_t HAL_GetTick(void);

/*
 * 软件 RTC: 以 __DATE__/__TIME__ (编译时刻) 为起点, 靠 HAL_GetTick 累加秒.
 * 不占用 RTC 外设 / 不改 .ioc; 断电后回到编译时刻, 可用 anim_clock_set() 校时.
 */
static anim_datetime_t s_now;
static uint32_t        s_last_ms;
static uint32_t        s_uptime;

static const char s_month_name[12][4] =
{
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
static const char s_week_name[7][4] =
{
    "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"
};

static uint8_t parse2(const char *p)
{
    uint8_t a = (p[0] == ' ') ? 0u : (uint8_t)(p[0] - '0');
    uint8_t b = (uint8_t)(p[1] - '0');
    return (uint8_t)(a * 10u + b);
}

static uint16_t parse4(const char *p)
{
    return (uint16_t)((uint16_t)(p[0] - '0') * 1000u +
                      (uint16_t)(p[1] - '0') * 100u +
                      (uint16_t)(p[2] - '0') * 10u +
                      (uint16_t)(p[3] - '0'));
}

static uint8_t month_from_name(const char *p)
{
    uint8_t i;
    for (i = 0; i < 12; i++)
    {
        if (p[0] == s_month_name[i][0] &&
            p[1] == s_month_name[i][1] &&
            p[2] == s_month_name[i][2])
        {
            return (uint8_t)(i + 1);
        }
    }
    return 1;
}

static uint8_t is_leap(uint16_t y)
{
    return (uint8_t)(((y % 4u == 0u) && (y % 100u != 0u)) || (y % 400u == 0u));
}

uint8_t anim_clock_days_in_month(uint16_t y, uint8_t m)
{
    static const uint8_t days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m < 1 || m > 12)
    {
        return 30;
    }
    if (m == 2 && is_leap(y))
    {
        return 29;
    }
    return days[m - 1];
}

/* Sakamoto 算法, 返回 0=Sun..6=Sat */
uint8_t anim_clock_calc_weekday(uint16_t y, uint8_t m, uint8_t d)
{
    static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int32_t yy = (int32_t)y;
    int32_t w;
    if (m < 1 || m > 12)
    {
        return 0;
    }
    if (m < 3)
    {
        yy -= 1;
    }
    w = (yy + yy / 4 - yy / 100 + yy / 400 + (int32_t)t[m - 1] + (int32_t)d) % 7;
    return (uint8_t)w;
}

static void load_compile_time(void)
{
    const char *d = __DATE__;     /* "Nov 28 2026" */
    const char *t = __TIME__;     /* "14:05:44"   */

    s_now.year  = parse4(d + 7);
    s_now.month = month_from_name(d);
    s_now.day   = parse2(d + 4);
    s_now.hour  = parse2(t);
    s_now.min   = parse2(t + 3);
    s_now.sec   = parse2(t + 6);
    s_now.weekday = anim_clock_calc_weekday(s_now.year, s_now.month, s_now.day);
}

static void advance_second(void)
{
    s_uptime++;
    s_now.sec++;
    if (s_now.sec < 60)
    {
        return;
    }
    s_now.sec = 0;
    if (++s_now.min < 60)
    {
        return;
    }
    s_now.min = 0;
    if (++s_now.hour < 24)
    {
        return;
    }
    s_now.hour = 0;
    s_now.weekday = (uint8_t)((s_now.weekday + 1u) % 7u);
    if (++s_now.day <= anim_clock_days_in_month(s_now.year, s_now.month))
    {
        return;
    }
    s_now.day = 1;
    if (++s_now.month <= 12)
    {
        return;
    }
    s_now.month = 1;
    s_now.year++;
}

void anim_clock_init(void)
{
    load_compile_time();
    s_last_ms = HAL_GetTick();
    s_uptime  = 0;
}

void anim_clock_task(uint32_t tick_ms)
{
    /* while 而非 if: 主循环被长任务卡住时也不会丢秒 */
    while ((uint32_t)(tick_ms - s_last_ms) >= 1000u)
    {
        s_last_ms += 1000u;
        advance_second();
    }
}

const anim_datetime_t *anim_clock_now(void)
{
    return &s_now;
}

void anim_clock_set(uint16_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s)
{
    uint8_t dim;
    s_now.year = y;
    s_now.month = (mo < 1 || mo > 12) ? 1 : mo;
    dim = anim_clock_days_in_month(y, s_now.month);
    s_now.day  = (d < 1 || d > dim) ? 1 : d;
    s_now.hour = (h > 23) ? 0 : h;
    s_now.min  = (mi > 59) ? 0 : mi;
    s_now.sec  = (s > 59) ? 0 : s;
    s_now.weekday = anim_clock_calc_weekday(s_now.year, s_now.month, s_now.day);
    s_last_ms = HAL_GetTick();
}

uint32_t anim_clock_uptime_s(void)
{
    return s_uptime;
}

const char *anim_clock_weekday_str(void)
{
    uint8_t w = s_now.weekday;
    if (w > 6)
    {
        w = 0;
    }
    return s_week_name[w];
}
