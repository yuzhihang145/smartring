/**
 * 作业7：FSMC TFT LCD 分屏显示 姓名 / 温湿度 / 工作时长 / 学号
 *
 * 现象：
 *   - 上电后 LCD 背光点亮（PD12 低电平点亮），屏幕分左右两屏
 *     顶栏：姓名 于志航
 *     左屏：温度、湿度、工作时长（时分秒）
 *     右屏：学号 249051191079
 *   - DHT11 每 2 秒采集一次；读数失败时显示 "--"
  *
  * 硬件（野火 F103VET6 指南者，见原理图确认）：
  *   LCD  : FSMC NE1/A16 + PD/PE 数据线，RST=PE1，BL=PD12
  *   DHT11: 自动探测 PB9 与 PE6（野火板载温湿度座为 PE6）
  *
  * 工作时长：TIM2 自由运行计数器（0.1ms/tick），轮询累计，
  *           不占用中断，不与 SysTick(DHT11 延时) 冲突。
  */
#include "bsp.h"
#include "stm32f10x.h"
#include "lcd.h"

#if (HOMEWORK_SEL == 7)

/*=============================================================================
 * 学号
 *=============================================================================*/
#define STUDENT_ID_PART1  "249051"
#define STUDENT_ID_PART2  "191079"

/*=============================================================================
 * USART1 轮询发送（上电打印 LCD ID，便于确认屏幕型号）
 *=============================================================================*/
static void DBG_USART1_Init(void)
{
    GPIO_InitTypeDef g;
    USART_InitTypeDef u;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    g.GPIO_Pin   = GPIO_Pin_9;
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &g);

    u.USART_BaudRate            = 115200;
    u.USART_WordLength          = USART_WordLength_8b;
    u.USART_StopBits            = USART_StopBits_1;
    u.USART_Parity              = USART_Parity_No;
    u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    u.USART_Mode                = USART_Mode_Tx;
    USART_Init(USART1, &u);
    USART_Cmd(USART1, ENABLE);
}

static void DBG_SendStr(const char *s)
{
    while (*s)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
        USART_SendData(USART1, (uint16_t)(uint8_t)*s++);
    }
}

static void DBG_SendHex16(uint16_t v)
{
    const char hex[] = "0123456789ABCDEF";
    char buf[6];
    buf[0] = '0'; buf[1] = 'x';
    buf[2] = hex[(v >> 12) & 0xF];
    buf[3] = hex[(v >>  8) & 0xF];
    buf[4] = hex[(v >>  4) & 0xF];
    buf[5] = hex[ v        & 0xF];
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, 0x0D);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, 0x0A);
    {
        uint8_t i;
        for (i = 0; i < 6; i++)
        {
            while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
            USART_SendData(USART1, (uint16_t)(uint8_t)buf[i]);
        }
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, 0x0D);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, 0x0A);
}

/*=============================================================================
 * DHT11（与作业6 相同的单总线时序，独立的静态实现）
 *=============================================================================*/
#define DHT11_PORT_B      GPIOB
#define DHT11_PIN_B       GPIO_Pin_9
#define DHT11_PORT_E      GPIOE
#define DHT11_PIN_E       GPIO_Pin_6

static GPIO_TypeDef *s_dht_port = GPIOB;
static uint16_t       s_dht_pin  = GPIO_Pin_9;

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

static void DHT11_Mode_Out(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = s_dht_pin;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(s_dht_port, &g);
}

static void DHT11_Mode_In(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = s_dht_pin;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(s_dht_port, &g);
}

static void DHT11_Low(void)    { GPIO_ResetBits(s_dht_port, s_dht_pin); }
static void DHT11_High(void)   { GPIO_SetBits(s_dht_port, s_dht_pin); }
static uint8_t DHT11_Read(void)
{
    return (uint8_t)GPIO_ReadInputDataBit(s_dht_port, s_dht_pin);
}

static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, dat = 0;
    uint32_t t;

    for (i = 0; i < 8; i++)
    {
        t = 0;
        while (DHT11_Read() == 0)
        {
            if (++t > 1000UL) return 0;
            Delay_us(1);
        }
        Delay_us(40);
        dat <<= 1;
        if (DHT11_Read() != 0) dat |= 1;

        t = 0;
        while (DHT11_Read() != 0)
        {
            if (++t > 1000UL) return 0;
            Delay_us(1);
        }
    }
    return dat;
}

/* 返回 0=成功 */
static uint8_t DHT11_ReadFrame(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5], i;
    uint32_t t;

    DHT11_Mode_Out();
    DHT11_Low();
    Delay_ms(20);
    DHT11_High();
    Delay_us(30);
    DHT11_Mode_In();

    t = 0;
    while (DHT11_Read() != 0)
    {
        if (++t > 200000UL) return 1;
        Delay_us(1);
    }
    t = 0;
    while (DHT11_Read() == 0)
    {
        if (++t > 200000UL) return 2;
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

    *humi = buf[0];
    *temp = buf[2];
    return 0;
}

static uint8_t DHT11_Try(GPIO_TypeDef *port, uint16_t pin,
                         uint8_t *temp, uint8_t *humi)
{
    uint8_t ret;
    s_dht_port = port;
    s_dht_pin  = pin;
    ret = DHT11_ReadFrame(temp, humi);
    DHT11_Mode_In();
    return ret;
}

/*=============================================================================
 * 工作时长时基：TIM2 自由运行，0.1ms/tick
 *=============================================================================*/
static volatile uint32_t s_ticks_0_1ms = 0;   /* 累计 0.1ms */
static uint16_t          s_last_cnt = 0;

static void WorkTime_TIM2_Init(void)
{
    TIM_TimeBaseInitTypeDef t;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    t.TIM_Period        = 0xFFFF;      /* 16 位自由运行，约 6.55s 溢出一次 */
    t.TIM_Prescaler     = 7200 - 1;    /* 72MHz/7200 = 10kHz -> 0.1ms */
    t.TIM_ClockDivision = TIM_CKD_DIV1;
    t.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &t);

    s_last_cnt = (uint16_t)TIM2->CNT;
    TIM_Cmd(TIM2, ENABLE);
}

static void WorkTime_Update(void)
{
    uint16_t cnt   = (uint16_t)TIM2->CNT;
    uint16_t delta = (uint16_t)(cnt - s_last_cnt);   /* 溢出自动按 65536 回绕 */
    s_last_cnt = cnt;
    s_ticks_0_1ms += delta;
}

/*=============================================================================
 * 界面绘制
 *=============================================================================*/
/* GBK 字节串（与 font.h 字库顺序一致） */
static const uint8_t s_hz_wendu[] = {0xCE, 0xC2, 0xB6, 0xC8};                 /* 温度 */
static const uint8_t s_hz_shidu[] = {0xCA, 0xAA, 0xB6, 0xC8};                 /* 湿度 */
static const uint8_t s_hz_gzsc[]  = {0xB9, 0xA4, 0xD7, 0xF7, 0xCA, 0xB1, 0xB3, 0xB4}; /* 工作时长 */
static const uint8_t s_hz_xuehao[]= {0xD1, 0xA7, 0xBA, 0xC5};                 /* 学号 */
static const uint8_t s_hz_name[]  = {0xD3, 0xDA, 0xD6, 0xBE, 0xBA, 0xBD};     /* 于志航 */

static void UI_DrawStatic(void)
{
    /* 顶部标题栏：蓝底白字显示姓名 */
    LCD_Fill(0, 0, LCD_WIDTH - 1, 39, LCD_BLUE);
    LCD_PutHZStrScale(8, 4, s_hz_name, 3, LCD_WHITE, LCD_BLUE, 2);       /* 于志航 */

    /* 分屏分割线 */
    LCD_DrawLineV(160, 40, LCD_HEIGHT - 1, LCD_CYAN);

    /* 左屏标签（放大值区域留空，由 UI_UpdateValues 填写） */
    LCD_PutHZStrScale(8, 48, s_hz_wendu, 2, LCD_YELLOW, LCD_BLACK, 1);  /* 温度 */
    LCD_PutHZStrScale(8, 100, s_hz_shidu, 2, LCD_YELLOW, LCD_BLACK, 1);  /* 湿度 */
    LCD_PutHZStrScale(8, 152, s_hz_gzsc, 4, LCD_GREEN, LCD_BLACK, 1);   /* 工作时长 */

    /* 右屏：学号标签 + 12 位拆两行放大显示 */
    LCD_PutHZStrScale(176, 52, s_hz_xuehao, 2, LCD_WHITE, LCD_BLACK, 1); /* 学号 */
    LCD_PutStrScale(176, 78, STUDENT_ID_PART1, LCD_WHITE, LCD_BLACK, 2);
    LCD_PutStrScale(176, 120, STUDENT_ID_PART2, LCD_WHITE, LCD_BLACK, 2);
    LCD_DrawLineH(164, 172, 312, LCD_GRAY);
}

static void UI_ShowNumber2(uint16_t x, uint16_t y, uint8_t v, uint16_t fg,
                           uint8_t scale)
{
    char buf[3];
    buf[0] = (char)('0' + v / 10);
    buf[1] = (char)('0' + v % 10);
    buf[2] = '\0';
    LCD_PutStrScale(x, y, buf, fg, LCD_BLACK, scale);
}

static void UI_UpdateValues(uint8_t temp, uint8_t humi, uint8_t valid)
{
    if (valid)
    {
        UI_ShowNumber2(8, 64, temp, LCD_RED, 2);
        LCD_PutCharScale(40, 64, 'C', LCD_RED, LCD_BLACK, 2);
        UI_ShowNumber2(8, 116, humi, LCD_CYAN, 2);
        LCD_PutCharScale(40, 116, '%', LCD_CYAN, LCD_BLACK, 2);
    }
    else
    {
        LCD_PutStrScale(8, 64, "--", LCD_RED, LCD_BLACK, 2);
        LCD_PutStrScale(8, 116, "--", LCD_CYAN, LCD_BLACK, 2);
    }

    /* 工作时长 HH:MM:SS */
    {
        uint32_t sec = s_ticks_0_1ms / 10UL;
        char buf[9];
        buf[0] = (char)('0' + (uint8_t)(sec / 3600UL / 10UL % 10UL));
        buf[1] = (char)('0' + (uint8_t)(sec / 3600UL % 10UL));
        buf[2] = ':';
        buf[3] = (char)('0' + (uint8_t)(sec / 60UL / 10UL % 10UL));
        buf[4] = (char)('0' + (uint8_t)(sec / 60UL % 10UL));
        buf[5] = ':';
        buf[6] = (char)('0' + (uint8_t)(sec / 10UL % 10UL));
        buf[7] = (char)('0' + (uint8_t)(sec % 10UL));
        buf[8] = '\0';
        LCD_PutStrScale(8, 174, buf, LCD_GREEN, LCD_BLACK, 2);
    }
}

/*=============================================================================
 * 作业7 入口
 *=============================================================================*/
void Homework7_Run(void)
{
    uint8_t temp = 0, humi = 0, ret, found;
    uint32_t last_read_tick = 0;

    /* 点亮 LCD */
    LCD_Init();

    /* 上电串口打印 LCD 控制器 ID（115200-8-N-1，PA9） */
    DBG_USART1_Init();
    DBG_SendStr("LCD ID:");
    DBG_SendHex16(LCD_ReadID());

    /* DHT11 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOE, ENABLE);

    /* 工作时长时基 */
    WorkTime_TIM2_Init();

    /* 静态界面 */
    UI_DrawStatic();
    UI_UpdateValues(0, 0, 0);        /* 先显示 "--" */

    /* DHT11 上电稳定并自动探测 */
    Delay_ms(1000);
    if (DHT11_Try(DHT11_PORT_B, DHT11_PIN_B, &temp, &humi) == 0)
    {
        found = 1;
        s_dht_port = DHT11_PORT_B;
        s_dht_pin  = DHT11_PIN_B;
    }
    else if (DHT11_Try(DHT11_PORT_E, DHT11_PIN_E, &temp, &humi) == 0)
    {
        found = 1;
        s_dht_port = DHT11_PORT_E;
        s_dht_pin  = DHT11_PIN_E;
    }
    else
    {
        s_dht_port = DHT11_PORT_B;
        s_dht_pin  = DHT11_PIN_B;
        DHT11_Mode_In();
        found = 0;
    }
    last_read_tick = s_ticks_0_1ms;

    while (1)
    {
        WorkTime_Update();

        /* 每 2 秒读一次 DHT11（传感器最小采样间隔），失败后下轮继续重试 */
        if ((uint32_t)(s_ticks_0_1ms - last_read_tick) >= 20000UL)
        {
            last_read_tick = s_ticks_0_1ms;
            ret = DHT11_ReadFrame(&temp, &humi);
            if (ret == 0)
            {
                found = 1;
            }
            else
            {
                /* 未锁定传感器时，两口轮流试，避免插在 PE6 却一直等 PB9 */
                found = 0;
                if (s_dht_port == DHT11_PORT_B)
                {
                    s_dht_port = DHT11_PORT_E;
                    s_dht_pin  = DHT11_PIN_E;
                }
                else
                {
                    s_dht_port = DHT11_PORT_B;
                    s_dht_pin  = DHT11_PIN_B;
                }
                DHT11_Mode_In();
            }
            UI_UpdateValues(temp, humi, found);
        }
        else
        {
            /* 工作时长每秒刷新 */
            static uint32_t s_last_show_sec = 0xFFFFFFFFUL;
            uint32_t sec = s_ticks_0_1ms / 10UL;
            if (sec != s_last_show_sec)
            {
                s_last_show_sec = sec;
                UI_UpdateValues(temp, humi, found);
            }
        }

        Delay_ms(20);
    }
}

#endif /* HOMEWORK_SEL == 7 */

/*********************************************END OF FILE**********************/
