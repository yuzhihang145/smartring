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

/**
  * 作业：蜂鸣器三长三短交替响
  *
  * 长响 600ms，短响 200ms，每次响之间停 200ms，一轮结束后停 1000ms 再循环。
  * 采用状态机 + 主循环 Tick 驱动，不占用定时器，也不阻塞按键扫描。
  */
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

/**
  * @brief  启动“三长三短交替响”，从头开始
  */
void BEEP_ThreeLongThreeShort_Start(void)
{
    s_pattern_run = 1;
    s_pattern_step = 0;
    s_pattern_phase = 0;
    s_pattern_tick = 0;
    BEEP_On();
}

/**
  * @brief  停止“三长三短交替响”，并关闭蜂鸣器
  */
void BEEP_ThreeLongThreeShort_Stop(void)
{
    s_pattern_run = 0;
    BEEP_Off();
}

/**
  * @brief  模式节拍：主循环每 BEEP_PATTERN_TICK_MS 毫秒调用一次
  */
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

/*********************************************END OF FILE**********************/
