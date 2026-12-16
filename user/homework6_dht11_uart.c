/**
  * 作业6：DHT11 温湿度检测 + 串口命令
  *
  * 现象：
  *   - 串口助手（USART1，115200-8-N-1）发送单个字符 '1'
  *     -> 返回当前温度、湿度；传感器没接或读失败会返回 Error
  *
  * 硬件（野火指南者 F103VET6）：
  *   DHT11 DATA = PB9（板上 U16 接口，已有 4.7K 上拉，无需外接电阻）
  *   VCC 接 3V3，GND 接 GND
  *   USART1_TX = PA9、USART1_RX = PA10（板载 CH340 USB 转串口）
  *
  * 说明：串口用轮询方式接收，DHT11 时序用 SysTick 轮询精确延时，
  *       不开启任何中断，不与其它作业冲突。
  */
#include "bsp.h"
#include "stm32f10x.h"

#if (HOMEWORK_SEL == 6)

#define DHT11_PORT      GPIOB
#define DHT11_PIN       GPIO_Pin_9

#define DHT11_LOW()     GPIO_ResetBits(DHT11_PORT, DHT11_PIN)
#define DHT11_HIGH()    GPIO_SetBits(DHT11_PORT, DHT11_PIN)
#define DHT11_READ()    GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)

/*=============================================================================
 * 精确微秒延时：SysTick 轮询 COUNTFLAG，不开启 TICKINT（不进中断）
 *=============================================================================*/
static void Delay_us(uint32_t us)
{
    SysTick->LOAD = us * (SystemCoreClock / 1000000UL) - 1UL;
    SysTick->VAL  = 0UL;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0UL)
    {
    }
    SysTick->CTRL = 0UL;
}

/*=============================================================================
 * DHT11 单总线时序
 *=============================================================================*/
static void DHT11_Mode_Out(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &g);
}

static void DHT11_Mode_In(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = DHT11_PIN;
    g.GPIO_Mode = GPIO_Mode_IN_FLOATING;   /* 板上有 4.7K 上拉 */
    GPIO_Init(DHT11_PORT, &g);
}

static void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    DHT11_Mode_In();      /* 空闲保持输入，由上拉拉高 */
}

/* 读一个字节（8 位）*/
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, dat = 0;
    uint32_t t;

    for (i = 0; i < 8; i++)
    {
        t = 0;
        while (DHT11_READ() == 0)           /* 等 50us 低电平起始结束 */
        {
            if (++t > 200000) return 0;
        }
        Delay_us(35);                        /* 35us 后采样：高=1，低=0 */
        dat <<= 1;
        if (DHT11_READ() != 0) dat |= 1;

        t = 0;
        while (DHT11_READ() != 0)           /* 等本 bit 高电平结束 */
        {
            if (++t > 200000) return 0;
        }
    }
    return dat;
}

/* 读一帧：返回 0=成功，1=无响应，2=无响应高，3=校验失败 */
static uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5], i;
    uint32_t t;

    /* 起始信号：主机拉低 >=18ms，再拉高 20~40us */
    DHT11_Mode_Out();
    DHT11_LOW();
    Delay_ms(20);
    DHT11_HIGH();
    Delay_us(30);
    DHT11_Mode_In();

    /* 等 DHT11 响应低电平（80us）*/
    t = 0;
    while (DHT11_READ() != 0)
    {
        if (++t > 200000) return 1;
        Delay_us(1);
    }
    /* 等 DHT11 响应高电平（80us）*/
    t = 0;
    while (DHT11_READ() == 0)
    {
        if (++t > 200000) return 2;
        Delay_us(1);
    }

    for (i = 0; i < 5; i++)
    {
        buf[i] = DHT11_ReadByte();
    }

    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
    {
        return 3;
    }

    *humi = buf[0];      /* 湿度整数 */
    *temp = buf[2];      /* 温度整数 */
    return 0;
}

/*=============================================================================
 * USART1 轮询发送 / 接收
 *=============================================================================*/
static void USART1_SendChar(uint8_t ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, ch);
}

static void USART1_SendStr(const char *s)
{
    while (*s)
    {
        USART1_SendChar((uint8_t)*s++);
    }
}

static void USART1_SendNum(uint8_t n)
{
    USART1_SendChar((uint8_t)('0' + n / 10));
    USART1_SendChar((uint8_t)('0' + n % 10));
}

static void USART1_Init(uint32_t baud)
{
    GPIO_InitTypeDef g;
    USART_InitTypeDef u;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    g.GPIO_Pin   = GPIO_Pin_9;                /* PA9 = TX */
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &g);

    g.GPIO_Pin  = GPIO_Pin_10;                /* PA10 = RX */
    g.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &g);

    u.USART_BaudRate            = baud;
    u.USART_WordLength          = USART_WordLength_8b;
    u.USART_StopBits            = USART_StopBits_1;
    u.USART_Parity              = USART_Parity_No;
    u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    u.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &u);

    USART_Cmd(USART1, ENABLE);
}

/*=============================================================================
 * 作业6 入口
 *=============================================================================*/
void Homework6_Run(void)
{
    uint8_t temp, humi, ret, cmd;

    USART1_Init(115200);
    DHT11_Init();
    LED_Init();
    LED_On(LED_G);                    /* 绿灯亮表示程序运行中 */

    Delay_ms(1000);                   /* DHT11 上电稳定 */
    USART1_SendStr("DHT11 Ready. Send '1' to read.\r\n");

    while (1)
    {
        if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET)
        {
            cmd = (uint8_t)USART_ReceiveData(USART1);
            if (cmd == '1')
            {
                ret = DHT11_Read(&temp, &humi);
                if (ret == 0)
                {
                    USART1_SendStr("Temp: ");
                    USART1_SendNum(temp);
                    USART1_SendStr(" C, Humi: ");
                    USART1_SendNum(humi);
                    USART1_SendStr(" %\r\n");
                }
                else
                {
                    USART1_SendStr("DHT11 Error(");
                    USART1_SendChar((uint8_t)('0' + ret));
                    USART1_SendStr(")\r\n");
                }
            }
            else if (cmd == '?')
            {
                USART1_SendStr("Send '1' to read DHT11.\r\n");
            }
        }
    }
}

#endif /* HOMEWORK_SEL == 6 */

/*********************************************END OF FILE**********************/
