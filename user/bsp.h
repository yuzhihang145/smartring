#ifndef __BSP_H
#define __BSP_H

#include <stdint.h>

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
void Homework3_Run(void);   /* 作业3：按键控 LED + 蜂鸣器响/停 */

#endif /* __BSP_H */

/*********************************************END OF FILE**********************/
