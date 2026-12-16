/**
  * 作业5：SysTick 精准时基控制 RGB 三色灯 + 串口命令控制（合并为一个作业）
  *
  * 现象：
  *   - 上电后 红 -> 绿 -> 蓝 三色循环点亮，每种颜色亮 500ms
  *     （由 SysTick 1ms 中断精准计时，比软件循环延时更准确）
  *   - 串口助手（USART1，115200-8-N-1）手动发送单个字符：
  *       '1' -> 蜂鸣器响          '2' -> 蜂鸣器停
  *       '3' -> RGB 全部点亮（暂停自动循环，保持全亮）
  *       '4' -> RGB 全部熄灭（暂停自动循环，保持全灭）
  *       '0' -> 恢复红绿蓝自动循环（附加命令，方便再次演示）
  *
  * 硬件（野火指南者 F103VET6）：
  *   LED_R = PB5、LED_G = PB0、LED_B = PB1（低电平点亮）
  *   BEEP  = PA8（高电平响）
  *   USART1_TX = PA9、USART1_RX = PA10（板载 CH340 USB 转串口）
  */
#include "bsp.h"
#include "stm32f10x.h"

#if (HOMEWORK_SEL == 5)

#define LED_CYCLE_MS    500U      /* 每种颜色点亮时间：500ms */
#define UART_BAUDRATE   115200U   /* 串口波特率 */

/* 中断与主循环共享的状态 */
static volatile uint16_t s_ms_counter  = 0;   /* 1ms 累计计数 */
static volatile uint8_t  s_color_index = 0;   /* 当前颜色序号 */
static volatile uint8_t  s_auto_mode   = 1;   /* 1=自动循环，0=串口手动接管 */

static const LED_Name_TypeDef led_colors[] = {LED_R, LED_G, LED_B};

/**
  * @brief  SysTick 1ms 中断：自动循环红绿蓝，每 500ms 换一种颜色。
  *         手动模式（收到 3/4）下不再自动换色。
  */
void Homework5_SysTick_IRQHandler(void)
{
    if (!s_auto_mode)
    {
        return;
    }

    s_ms_counter++;
    if (s_ms_counter >= LED_CYCLE_MS)
    {
        s_ms_counter = 0;
        s_color_index = (uint8_t)((s_color_index + 1U) % 3U);

        LED_Off(LED_ALL);
        LED_On(led_colors[s_color_index]);
    }
}

/**
  * @brief  USART1 接收中断：解析命令 1/2/3/4（另附 0 用于恢复自动循环）。
  *         修改 LED 与模式的动作放在关中断临界区，避免被 SysTick 打断。
  */
void Homework5_USART1_IRQHandler(void)
{
    uint16_t data;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        data = USART_ReceiveData(USART1);   /* 读 DR 会清除 RXNE 标志 */

        switch (data)
        {
            case '1':                 /* 蜂鸣器响 */
                BEEP_On();
                break;

            case '2':                 /* 蜂鸣器停 */
                BEEP_Off();
                break;

            case '3':                 /* 全部 RGB 亮，暂停自动循环 */
                __disable_irq();
                s_auto_mode  = 0;
                s_ms_counter = 0;
                LED_On(LED_ALL);
                __enable_irq();
                break;

            case '4':                 /* 全部 RGB 灭，暂停自动循环 */
                __disable_irq();
                s_auto_mode  = 0;
                s_ms_counter = 0;
                LED_Off(LED_ALL);
                __enable_irq();
                break;

            case '0':                 /* 恢复红绿蓝自动循环 */
                __disable_irq();
                s_auto_mode   = 1;
                s_ms_counter  = 0;
                s_color_index = 0;
                LED_Off(LED_ALL);
                LED_On(led_colors[s_color_index]);
                __enable_irq();
                break;

            default:
                break;
        }
    }
}

/**
  * @brief  初始化 USART1：PA9(TX)/PA10(RX)，115200-8-N-1，使能接收中断
  */
static void USART1_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* GPIOA、USART1 均挂在 APB2 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    /* PA9 -> USART1_TX，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10 -> USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* 接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

void Homework5_Run(void)
{
    /* 中断优先级分组：2 位抢占、2 位子优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    BEEP_Init();
    LED_Init();

    BEEP_Off();
    LED_Off(LED_ALL);

    s_auto_mode   = 1;
    s_color_index = 0;
    s_ms_counter  = 0;
    LED_On(led_colors[s_color_index]);   /* 初始红灯亮 */

    USART1_Init(UART_BAUDRATE);

    /* SysTick 1ms 中断：SystemCoreClock/1000 = 72000 -> 1ms */
    SysTick_Config(SystemCoreClock / 1000UL);

    while (1)
    {
        /* 红绿蓝循环与串口控制全部在中断中完成 */
    }
}

#endif /* HOMEWORK_SEL == 5 */

/*********************************************END OF FILE**********************/
