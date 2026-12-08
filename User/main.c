#include "stm32f10x.h"

/* Ò°»ð£ºBEEP½ÓPAB£¬¸ßµçÆ½ÏìÉ */
#define BEEP_PORT        GPIOA
#define BEEP_PIN         GPIO_Pin_8
#define BEEP_PORT_CLK    RCC_APB2Periph_GPIOA

/* Ê¹ÓÃSys Tick ÊµÏÖºÁÃëÑÓÊ±£¬²»ÐèÒª */
static void Delay_ms(uint32_t ms)
{
    SysTick->LOAD = SystemCoreClock / 1000UL - 1UL;
    SysTick->VAL  = 0UL;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while (ms--)
    {
        SysTick->VAL = 0UL;
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0UL)
        {
        }
    }

    SysTick->CTRL = 0UL;
}

static void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_PORT_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);  
}

static void BEEP_On(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);    
}

static void BEEP_Off(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);  
}

/*  */
static void BEEP_Beep(uint32_t on_ms, uint32_t off_ms)
{
    BEEP_On();
    Delay_ms(on_ms);
    BEEP_Off();
    Delay_ms(off_ms);
}

int main(void)
{
    BEEP_Init();

    while (1)
    {
        BEEP_Beep(150, 200);
        BEEP_Beep(150, 200);   
        BEEP_Beep(600, 1200);   
    }
}


/*********************************************END OF FILE**********************/
