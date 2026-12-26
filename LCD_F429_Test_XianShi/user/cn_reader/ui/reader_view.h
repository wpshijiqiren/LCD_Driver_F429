#ifndef __READER_VIEW_H
#define __READER_VIEW_H

#include <stdint.h>

/* 阅读器视图: 标题栏 + 正文可视区 + 进度条 + 底栏 */
void     reader_view_init(void);
void     reader_view_task(uint32_t tick_ms);   /* 主循环里周期调用 */
uint16_t reader_view_total_lines(void);
uint16_t reader_view_top_line(void);

#endif
