#include "cn_reader/reader_app.h"
#include "cn_reader/ui/reader_input.h"
#include "cn_reader/ui/reader_view.h"

/* 不 include main.h, 避免把 HAL 头文件链拖进本模块; 链接期由 HAL 库提供 */
extern uint32_t HAL_GetTick(void);

void cn_reader_init(void)
{
    reader_input_init(HAL_GetTick());
    reader_view_init();
}

void cn_reader_task(void)
{
    reader_view_task(HAL_GetTick());
}
