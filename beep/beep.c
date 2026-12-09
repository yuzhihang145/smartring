#include "beep.h"
#include "delay.h"
#include "stm32f10x.h"

/* 野火开发板蜂鸣器：BEEP 接 PA8，高电平响 */
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8
#define BEEP_PORT_CLK   RCC_APB2Periph_GPIOA

/**
  * @brief  初始化蜂鸣器 GPIO
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_PORT_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

/**
  * @brief  蜂鸣器响
  */
void BEEP_On(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
}

/**
  * @brief  蜂鸣器关
  */
void BEEP_Off(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

/**
  * @brief  响 on_ms 毫秒，停 off_ms 毫秒
  */
void BEEP_Beep(uint32_t on_ms, uint32_t off_ms)
{
    BEEP_On();
    Delay_ms(on_ms);
    BEEP_Off();
    Delay_ms(off_ms);
}

/**
  * @brief  完整提示音：3 短 + 3 长，保持原 main.c 中的节奏
  */
void BEEP_Alert(void)
{
    BEEP_Beep(150, 200);
    BEEP_Beep(150, 200);
    BEEP_Beep(150, 200);

    BEEP_Beep(600, 1200);
    BEEP_Beep(600, 1200);
    BEEP_Beep(600, 1200);
}

/*********************************************END OF FILE**********************/
