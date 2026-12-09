#include "bsp.h"
#include "stm32f10x.h"

/*=============================================================================
 * 延时模块：软件循环延时，不使用 SysTick，也不使用任何 TIM 定时器
 *=============================================================================*/
void Delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms--)
    {
        /* 每次循环约 6 个指令周期，按 72MHz 主频粗略校准约 1ms */
        for (i = 0; i < (SystemCoreClock / 6000UL); i++)
        {
            __NOP();
        }
    }
}

/*=============================================================================
 * 蜂鸣器模块：野火开发板 BEEP 接 PA8，高电平响
 *=============================================================================*/
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8
#define BEEP_PORT_CLK   RCC_APB2Periph_GPIOA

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

void BEEP_On(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
}

void BEEP_Off(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

void BEEP_Beep(uint32_t on_ms, uint32_t off_ms)
{
    BEEP_On();
    Delay_ms(on_ms);
    BEEP_Off();
    Delay_ms(off_ms);
}

/* 完整提示音：3 短 + 3 长 */
void BEEP_Alert(void)
{
    BEEP_Beep(150, 200);
    BEEP_Beep(150, 200);
    BEEP_Beep(150, 200);

    BEEP_Beep(600, 1200);
    BEEP_Beep(600, 1200);
    BEEP_Beep(600, 1200);
}

/* 作业：三长三短交替响
   长响 600ms，短响 200ms，每声之间停 200ms，一轮结束停 1000ms 再循环。
   状态机 + 主循环 Tick 驱动，不占用定时器，也不阻塞按键扫描。 */
#if BEEP_PATTERN_GROUPED
static const uint16_t s_beep_on_ms[6]  = {600, 600, 600, 200, 200, 200};
#else
static const uint16_t s_beep_on_ms[6]  = {600, 200, 600, 200, 600, 200};
#endif
static const uint16_t s_beep_off_ms[6] = {200, 200, 200, 200, 200, 1000};

static uint8_t  s_pattern_run   = 0;
static uint8_t  s_pattern_step  = 0;
static uint8_t  s_pattern_phase = 0;   /* 0：响；1：停 */
static uint16_t s_pattern_tick  = 0;

void BEEP_ThreeLongThreeShort_Start(void)
{
    s_pattern_run = 1;
    s_pattern_step = 0;
    s_pattern_phase = 0;
    s_pattern_tick = 0;
    BEEP_On();
}

void BEEP_ThreeLongThreeShort_Stop(void)
{
    s_pattern_run = 0;
    BEEP_Off();
}

void BEEP_Pattern_Tick(void)
{
    uint16_t target;

    if (!s_pattern_run)
    {
        return;
    }

    if (s_pattern_phase == 0U)
    {
        target = (uint16_t)(s_beep_on_ms[s_pattern_step] / BEEP_PATTERN_TICK_MS);
    }
    else
    {
        target = (uint16_t)(s_beep_off_ms[s_pattern_step] / BEEP_PATTERN_TICK_MS);
    }

    s_pattern_tick++;
    if (s_pattern_tick < target)
    {
        return;
    }

    s_pattern_tick = 0;
    if (s_pattern_phase == 0U)
    {
        s_pattern_phase = 1U;
        BEEP_Off();
    }
    else
    {
        s_pattern_phase = 0U;
        s_pattern_step = (uint8_t)((s_pattern_step + 1U) % 6U);
        BEEP_On();
    }
}

/*=============================================================================
 * LED 模块：野火开发板 RGB LED 低电平点亮
 *   LED_G -> PB0    LED_B -> PB1    LED_R -> PB5
 *=============================================================================*/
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

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    GPIO_SetBits(LED_GPIO_PORT, LED_ALL_PIN);   /* 低电平点亮，输出高电平熄灭 */
}

void LED_On(LED_Name_TypeDef led)
{
    GPIO_ResetBits(LED_GPIO_PORT, LED_GetPin(led));
}

void LED_Off(LED_Name_TypeDef led)
{
    GPIO_SetBits(LED_GPIO_PORT, LED_GetPin(led));
}

void LED_Toggle(LED_Name_TypeDef led)
{
    uint16_t pin = LED_GetPin(led);

    if (pin == 0)
    {
        return;
    }

    if ((LED_GPIO_PORT->ODR & pin) == pin)   /* 当前高电平，LED 灭 */
    {
        GPIO_ResetBits(LED_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(LED_GPIO_PORT, pin);
    }
}

/*=============================================================================
 * 按键模块：野火开发板按键按下接 3V3，松开由外部 4.7K 电阻下拉到 GND
 *   KEY1 -> PA0    KEY2 -> PC13
 *=============================================================================*/
#define KEY1_GPIO_PORT   GPIOA
#define KEY1_GPIO_CLK    RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN    GPIO_Pin_0

#define KEY2_GPIO_PORT   GPIOC
#define KEY2_GPIO_CLK    RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN    GPIO_Pin_13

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

uint8_t KEY1_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET) ? 1 : 0;
}

uint8_t KEY2_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET) ? 1 : 0;
}

/*********************************************END OF FILE**********************/
