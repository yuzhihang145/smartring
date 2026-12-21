#ifndef __BSP_H
#define __BSP_H

#include <stdint.h>

/* 作业选择（统一入口 main.c 与中断文件共用）：
 *   1=蜂鸣器短短长  2=蜂鸣器三长三短  3=按键控LED+蜂鸣器(轮询)
 *   4=按键控LED+蜂鸣器(外部中断+定时器)
 *   5=SysTick精准控制红绿蓝三色循环(500ms)+串口1/2/3/4控制
 *   6=DHT11温湿度检测(PB9)+串口发1返回温湿度
 *   7=FSMC LCD分屏显示温湿度+工作时长+学号+MPU6050计步(KEY1切屏,默认) */
#ifndef HOMEWORK_SEL
#define HOMEWORK_SEL  7
#endif

/*=============================================================================
 * 延时模块
 *=============================================================================*/
void Delay_ms(uint32_t ms);

/*=============================================================================
 * 蜂鸣器模块
 *=============================================================================*/
/* 三长三短交替响：由主循环每 BEEP_PATTERN_TICK_MS 毫秒调用 Tick 驱动 */
#define BEEP_PATTERN_TICK_MS    10U
#define BEEP_PATTERN_GROUPED    0U   /* 0=长短交替(长-短-长-短-长-短)；1=先三长再三短 */

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Beep(uint32_t on_ms, uint32_t off_ms);
void BEEP_Alert(void);
void BEEP_ThreeLongThreeShort_Start(void);
void BEEP_ThreeLongThreeShort_Stop(void);
void BEEP_Pattern_Tick(void);

/*=============================================================================
 * LED 模块
 *=============================================================================*/
typedef enum
{
    LED_G = 0,
    LED_B,
    LED_R,
    LED_ALL
} LED_Name_TypeDef;

void LED_Init(void);
void LED_On(LED_Name_TypeDef led);
void LED_Off(LED_Name_TypeDef led);
void LED_Toggle(LED_Name_TypeDef led);

/*=============================================================================
 * 按键模块
 *=============================================================================*/
void KEY_Init(void);
uint8_t KEY1_IsPressed(void);
uint8_t KEY2_IsPressed(void);

/*=============================================================================
 * 三个作业模块（在 main.c 里用 HOMEWORK_SEL 选择运行哪一个）
 *=============================================================================*/
void Homework1_Run(void);   /* 作业1：蜂鸣器短短长 */
void Homework2_Run(void);   /* 作业2：蜂鸣器三长三短 */
void Homework3_Run(void);   /* 作业3：按键控 LED + 蜂鸣器响/停（轮询） */
void Homework4_Run(void);   /* 作业4：按键控 LED + 蜂鸣器响/停（外部中断+定时器） */
void Homework5_Run(void);   /* 作业5：SysTick红绿蓝500ms循环 + 串口1/2/3/4控制 */
void Homework6_Run(void);   /* 作业6：DHT11温湿度(PB9) + 串口发1返回温湿度 */
void Homework7_Run(void);   /* 作业7：FSMC LCD分屏 温湿度/工作时长/学号/MPU6050计步 */

/*=============================================================================
 * 作业4 中断相关（在 stm32f10x_it.c 的中断服务函数里使用）
 *=============================================================================*/
#if (HOMEWORK_SEL == 4)
extern volatile uint8_t g_key1_event;   /* KEY1 按下事件 */
extern volatile uint8_t g_key2_event;   /* KEY2 按下事件 */
extern volatile uint8_t g_led_on;       /* LED 亮灭状态 */
extern volatile uint8_t g_buzzer_on;    /* 蜂鸣器响停状态 */
extern volatile uint16_t g_timer_1ms;   /* 1ms 时基计数 */
void Homework4_TIM2_IRQHandler(void);
void Homework4_EXTI0_IRQHandler(void);
void Homework4_EXTI13_IRQHandler(void);
#endif

/*=============================================================================
 * 作业5 中断相关（在 stm32f10x_it.c 的中断服务函数里使用）
 *=============================================================================*/
#if (HOMEWORK_SEL == 5)
void Homework5_SysTick_IRQHandler(void);   /* SysTick 1ms 时基：红绿蓝循环 */
void Homework5_USART1_IRQHandler(void);    /* USART1 接收命令 1/2/3/4 */
#endif

#endif /* __BSP_H */

/*********************************************END OF FILE**********************/
