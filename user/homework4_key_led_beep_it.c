/**
  * 作业4：按键控制 LED 灯 + 按键2 控制蜂鸣器响/停（外部中断 + 定时器版）
  *
  * 现象：上电 LED 初始点亮（绿→蓝→红循环）
  *       KEY1(PA0)  按一下灭，再按亮，交替
  *       KEY2(PC13) 按一下蜂鸣器持续响，再按停止
  *
  * 实现：
  *   - 外部中断 EXTI0(PA0)、EXTI13(PC13) 下降沿触发按键检测
  *   - 定时器 TIM2 每 1ms 中断一次，提供时基：按键消抖 + LED 换色
  *   - 中断服务函数在 stm32f10x_it.c 中，通过 bsp.h 声明的接口交互
  */
#include "bsp.h"
#include "stm32f10x.h"

#if (HOMEWORK_SEL == 4)

#define LED_COLOR_INTERVAL_MS  300U

/* 供中断服务函数访问的全局状态 */
volatile uint8_t  g_key1_event  = 0;
volatile uint8_t  g_key2_event  = 0;
volatile uint8_t  g_led_on      = 1;
volatile uint8_t  g_buzzer_on   = 0;
volatile uint16_t g_timer_1ms   = 0;

/* 本模块内部使用 */
static volatile uint16_t s_color_cnt   = 0;
static volatile uint8_t  s_color_index = 0;
static uint16_t          s_key1_debounce = 0;
static uint16_t          s_key2_debounce = 0;
static const LED_Name_TypeDef led_colors[] = {LED_G, LED_B, LED_R};

/**
  * @brief  TIM2：1ms 时基中断处理
  *         - 按键消抖计时（20ms）
  *         - LED 点亮时每 300ms 换色
  */
void Homework4_TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

        g_timer_1ms++;

        /* 消抖计时，到 20ms 后置位有效事件 */
        if (s_key1_debounce > 0)
        {
            s_key1_debounce--;
            if (s_key1_debounce == 0)
            {
                g_key1_event = 1;
            }
        }
        if (s_key2_debounce > 0)
        {
            s_key2_debounce--;
            if (s_key2_debounce == 0)
            {
                g_key2_event = 1;
            }
        }

        /* LED 点亮时，绿→蓝→红循环 */
        if (g_led_on)
        {
            s_color_cnt++;
            if (s_color_cnt >= LED_COLOR_INTERVAL_MS)
            {
                s_color_cnt = 0;
                s_color_index = (uint8_t)((s_color_index + 1U) % 3U);
                LED_Off(LED_ALL);
                LED_On(led_colors[s_color_index]);
            }
        }
    }
}

/**
  * @brief  EXTI0：KEY1(PA0) 外部中断，启动消抖计时
  */
void Homework4_EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line0) != RESET)
    {
        EXTI_ClearITPendingBit(EXTI_Line0);
        s_key1_debounce = 20;   /* 20ms 后确认按键有效 */
    }
}

/**
  * @brief  EXTI15_10：KEY2(PC13) 外部中断，启动消抖计时
  */
void Homework4_EXTI13_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line13) != RESET)
    {
        EXTI_ClearITPendingBit(EXTI_Line13);
        s_key2_debounce = 20;   /* 20ms 后确认按键有效 */
    }
}

/**
  * @brief  初始化 TIM2 为 1ms 更新中断
  *         APB1 定时器时钟 72MHz，7200 分频 → 10kHz，ARR=10 → 1ms
  */
static void TIM2_Init_1ms(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseStructure.TIM_Period        = 10 - 1;
    TIM_TimeBaseStructure.TIM_Prescaler     = 7200 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  初始化外部中断 EXTI0(PA0) 与 EXTI13(PC13)
  *         按键按下接 3V3（高电平有效），故用上升沿触发
  */
static void EXTI_Key_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /* KEY1 -> PA0 -> EXTI0 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    EXTI_InitStructure.EXTI_Line    = EXTI_Line0;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* KEY2 -> PC13 -> EXTI13（与 EXTI10~15 共用中断向量） */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);
    EXTI_InitStructure.EXTI_Line    = EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

void Homework4_Run(void)
{
    /* 中断优先级分组：2 位抢占、2 位子优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    BEEP_Init();
    LED_Init();
    KEY_Init();

    LED_Off(LED_ALL);
    LED_On(LED_G);      /* 初始绿色亮 */
    BEEP_Off();         /* 初始不响 */

    g_led_on    = 1;
    g_buzzer_on = 0;
    s_color_index = 0;
    s_color_cnt   = 0;

    EXTI_Key_Init();
    TIM2_Init_1ms();

    while (1)
    {
        /* KEY1 事件：翻转 LED 亮灭 */
        if (g_key1_event)
        {
            g_key1_event = 0;
            g_led_on = !g_led_on;

            if (g_led_on)
            {
                s_color_index = 0;
                s_color_cnt   = 0;
                LED_Off(LED_ALL);
                LED_On(led_colors[s_color_index]);
            }
            else
            {
                LED_Off(LED_ALL);
            }
        }

        /* KEY2 事件：翻转蜂鸣器 响/停 */
        if (g_key2_event)
        {
            g_key2_event = 0;
            g_buzzer_on = !g_buzzer_on;

            if (g_buzzer_on)
            {
                BEEP_On();
            }
            else
            {
                BEEP_Off();
            }
        }
    }
}

#endif /* HOMEWORK_SEL == 4 */

/*********************************************END OF FILE**********************/
