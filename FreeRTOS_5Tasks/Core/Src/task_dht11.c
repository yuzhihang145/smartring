/**
  ******************************************************************************
  * @file           : task_dht11.c
  * @brief          : DHT11 任务：2s 周期采集温湿度，通过队列发给 USART 任务；
  *                    收到任务通知可立即采集一次。
  *                    微秒延时使用 Cortex-M3 DWT 周期计数器，不依赖 SysTick。
  ******************************************************************************
  */
#include "app_config.h"
#include "task_dht11.h"
#include "task_usart.h"

/* ==================== DWT 微秒延时 ==================== */
static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    /* SystemCoreClock = 72MHz 时，1us = 72 个周期 */
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks)
    {
        /* 空转等待 */
    }
}

/* ==================== 数据线方向切换 ==================== */
static void DHT11_ModeOutput(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = DHT11_GPIO_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT11_GPIO_PORT, &gpio);
}

static void DHT11_ModeInput(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = DHT11_GPIO_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_GPIO_PORT, &gpio);
}

/* ==================== 读取一次 DHT11 ==================== */
static BaseType_t DHT11_Read(DHT11_Data_t *out)
{
    uint8_t buf[5] = {0};
    uint32_t timeout;

    /* 起始信号（20ms）放在临界区外，避免长时间关中断影响系统节拍 */
    DHT11_ModeOutput();
    HAL_GPIO_WritePin(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_PIN_RESET);
    DHT11_DelayUs(20000);

    /* 从拉高开始进入临界区：响应检测 + 40bit 读取总共约 4ms */
    taskENTER_CRITICAL();

    HAL_GPIO_WritePin(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_PIN_SET);
    DHT11_DelayUs(40);
    DHT11_ModeInput();

    /* 等待 DHT11 响应低电平 */
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_SET)
    {
        if (++timeout > 200U) goto read_fail;   /* 200us 超时：传感器无响应 */
        DHT11_DelayUs(1);
    }

    /* 等待响应低电平结束（约 80us） */
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_RESET)
    {
        if (++timeout > 200U) goto read_fail;
        DHT11_DelayUs(1);
    }

    /* 等待响应高电平结束（约 80us） */
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_SET)
    {
        if (++timeout > 200U) goto read_fail;
        DHT11_DelayUs(1);
    }

    /* 读取 5 字节（湿度整数/小数、温度整数/小数、校验和） */
    for (uint8_t i = 0; i < 5; i++)
    {
        uint8_t byte = 0;
        for (uint8_t j = 0; j < 8; j++)
        {
            /* 每 bit 以约 50us 低电平开始 */
            timeout = 0;
            while (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_RESET)
            {
                if (++timeout > 200U) goto read_fail;
                DHT11_DelayUs(1);
            }

            /* 延时 35us 后采样：仍为高则是 1，已变低则是 0 */
            DHT11_DelayUs(35);
            byte <<= 1;
            if (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_SET)
            {
                byte |= 1U;
            }

            /* 等待本 bit 高电平结束 */
            timeout = 0;
            while (HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == GPIO_PIN_SET)
            {
                if (++timeout > 100U) goto read_fail;
                DHT11_DelayUs(1);
            }
        }
        buf[i] = byte;
    }

    taskEXIT_CRITICAL();

    out->humidity_int = buf[0];
    out->humidity_dec = buf[1];
    out->temp_int     = buf[2];
    out->temp_dec     = buf[3];
    out->checksum     = buf[4];
    /* 校验和：前四字节之和等于第五字节 */
    out->valid = ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) ? 1U : 0U;

    return (out->valid) ? pdTRUE : pdFALSE;

read_fail:
    taskEXIT_CRITICAL();
    return pdFALSE;
}

/* ==================== DHT11 任务 ==================== */
void DHT_Task(void *argument)
{
    (void)argument;
    DHT11_Data_t data;
    uint32_t notifyValue;

    /* 使能 DWT 周期计数器（Cortex-M3 支持） */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* 上电后等待传感器稳定 */
    vTaskDelay(pdMS_TO_TICKS(1000));

    for (;;)
    {
        if (DHT11_Read(&data) == pdTRUE)
        {
            /* 队列满时直接丢弃本次数据（不阻塞） */
            xQueueSend(g_dhtQueue, &data, 0);
        }
        else
        {
            USART_SendString("[DHT11] No response, check wiring / pull-up\r\n");
        }

        /* 2s 周期；若收到通知（串口 T 命令）则立即唤醒进行下一次采集 */
        xTaskNotifyWait(0x00, 0xFFFFFFFF, &notifyValue, pdMS_TO_TICKS(2000));
        (void)notifyValue;
    }
}
