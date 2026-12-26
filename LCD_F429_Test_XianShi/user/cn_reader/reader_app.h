#ifndef __READER_APP_H
#define __READER_APP_H

#include <stdint.h>

/* 置 0 可完整回退到工程原有 LCD demo (main.c 里改这一处即可) */
#ifndef CN_READER_ENABLE
#define CN_READER_ENABLE 1
#endif

/* 唯一对 main.c 暴露的两个接口 */
void cn_reader_init(void);
void cn_reader_task(void);

#endif
