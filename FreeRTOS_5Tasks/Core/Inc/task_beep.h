#ifndef __TASK_BEEP_H
#define __TASK_BEEP_H

#include "main.h"

void BEEP_Task(void *argument);
void Beep_On(void);
void Beep_Off(void);
void Beep_BeepMs(uint32_t ms);   /* 只能在任务中调用（内部使用 vTaskDelay） */

#endif /* __TASK_BEEP_H */
