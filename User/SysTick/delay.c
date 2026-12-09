#include "delay.h"
#include "stm32f10x.h"

/**
  * @brief  毫秒级软件延时，不使用 SysTick，也不使用任何 TIM 定时器
  * @param  ms 延时的毫秒数
  * @note   按 72MHz 主频粗略校准，满足按键消抖和简单蜂鸣控制即可
  */
void Delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms--)
    {
        /* 每次循环约 6 个指令周期，SystemCoreClock/6000 约为 1ms */
        for (i = 0; i < (SystemCoreClock / 6000UL); i++)
        {
            __NOP();
        }
    }
}

/*********************************************END OF FILE**********************/
