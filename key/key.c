#include "key.h"
#include "stm32f10x.h"

/* 野火开发板按键：按下接 3V3，松开由外部 4.7K 电阻下拉到 GND */
#define KEY1_GPIO_PORT   GPIOA
#define KEY1_GPIO_CLK    RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN    GPIO_Pin_0   /* KEY1 -> PA0 */

#define KEY2_GPIO_PORT   GPIOC
#define KEY2_GPIO_CLK    RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN    GPIO_Pin_13  /* KEY2 -> PC13 */

/**
  * @brief  初始化 KEY1、KEY2
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  KEY1 是否按下
  * @retval 1：按下，0：松开
  */
uint8_t KEY1_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET) ? 1 : 0;
}

/**
  * @brief  KEY2 是否按下
  * @retval 1：按下，0：松开
  */
uint8_t KEY2_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET) ? 1 : 0;
}

/*********************************************END OF FILE**********************/
