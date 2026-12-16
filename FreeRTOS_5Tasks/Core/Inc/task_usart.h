#ifndef __TASK_USART_H
#define __TASK_USART_H

#include <stdarg.h>
#include "main.h"

void USART_Task(void *argument);
void USART_SendString(const char *str);
void USART_Printf(const char *fmt, ...);

#endif /* __TASK_USART_H */
