#include "led.h"
#include "stm32f10x.h"

/* 野火开发板 RGB LED：低电平点亮
   LED_G -> PB0 (FB0 / TIM3_CH3)
   LED_B -> PB1 (FB1 / TIM3_CH4)
   LED_R -> PB5 (FB3 / TIM3_CH2)
*/
#define LED_GPIO_PORT   GPIOB
#define LED_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_G_PIN       GPIO_Pin_0
#define LED_B_PIN       GPIO_Pin_1
#define LED_R_PIN       GPIO_Pin_5
#define LED_ALL_PIN     (LED_G_PIN | LED_B_PIN | LED_R_PIN)

static uint16_t LED_GetPin(LED_Name_TypeDef led)
{
    switch (led)
    {
        case LED_G:   return LED_G_PIN;
        case LED_B:   return LED_B_PIN;
        case LED_R:   return LED_R_PIN;
        case LED_ALL: return LED_ALL_PIN;
        default:      return 0;
    }
}

/**
  * @brief  初始化 RGB LED GPIO，默认全部熄灭
  */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    GPIO_SetBits(LED_GPIO_PORT, LED_ALL_PIN);   /* 低电平点亮，所以输出高电平熄灭 */
}

/**
  * @brief  点亮指定 LED
  */
void LED_On(LED_Name_TypeDef led)
{
    GPIO_ResetBits(LED_GPIO_PORT, LED_GetPin(led));
}

/**
  * @brief  熄灭指定 LED
  */
void LED_Off(LED_Name_TypeDef led)
{
    GPIO_SetBits(LED_GPIO_PORT, LED_GetPin(led));
}

/**
  * @brief  翻转指定 LED
  */
void LED_Toggle(LED_Name_TypeDef led)
{
    uint16_t pin = LED_GetPin(led);

    if (pin == 0)
    {
        return;
    }

    if ((LED_GPIO_PORT->ODR & pin) == pin)   /* 当前为高电平，LED 灭 */
    {
        GPIO_ResetBits(LED_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(LED_GPIO_PORT, pin);
    }
}

/*********************************************END OF FILE**********************/
