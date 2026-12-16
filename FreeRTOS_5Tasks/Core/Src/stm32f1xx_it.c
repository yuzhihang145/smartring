/**
  ******************************************************************************
  * @file           : stm32f1xx_it.c
  * @brief          : 中断服务程序
  *                    注意：SVC_Handler / PendSV_Handler / SysTick_Handler
  *                    已在 FreeRTOSConfig.h 中映射给 FreeRTOS 内核，
  *                    本文件不要重复定义这三个函数。
  ******************************************************************************
  */
#include "main.h"
#include "stm32f1xx_it.h"
#include "FreeRTOS.h"
#include "task.h"

/******************************************************************************/
/*           Cortex-M3 处理器中断处理函数                                        */
/******************************************************************************/

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    /* 进入硬件错误：停机等待调试器分析 */
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

/* SVC_Handler / PendSV_Handler / SysTick_Handler 由 FreeRTOS 提供，此处不再定义 */

/******************************************************************************/
/*                 外设中断处理函数                                               */
/******************************************************************************/

void USART1_IRQHandler(void)
{
    /* 回调 HAL_UART_RxCpltCallback 在 task_usart.c 中实现 */
    HAL_UART_IRQHandler(&huart1);
}
