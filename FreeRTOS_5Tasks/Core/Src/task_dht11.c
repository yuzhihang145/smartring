#include "app_config.h"
#include "task_dht11.h"
#include "task_usart.h"

#define DHT_PORT    DHT_GPIO_PORT

/* DWT 周期计数器做微秒延时，不占用 SysTick */
static void DlyUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks) {}
}

static void ModeOut(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = DHT_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT_PORT, &g);
}

static void ModeIn(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = DHT_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DHT_PORT, &g);
}

static uint8_t ReadByte(void)
{
    uint8_t i, d = 0;
    uint32_t t;
    for (i = 0; i < 8; i++)
    {
        t = 0;
        while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_RESET)
        {
            if (++t > 200000U) return 0;
        }
        DlyUs(35);
        d <<= 1;
        if (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET) d |= 1U;
        t = 0;
        while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET)
        {
            if (++t > 200000U) return 0;
        }
    }
    return d;
}

/* 返回 0=成功；数据写入 temp/humi（整数部分） */
uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi)
{
    uint8_t b[5] = {0}, i;
    uint32_t t;

    ModeOut();
    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_RESET);
    DlyUs(18000);
    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_SET);
    DlyUs(30);
    ModeIn();

    taskENTER_CRITICAL();

    t = 0;
    while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET)
    {
        if (++t > 200000U) goto fail;
    }
    t = 0;
    while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_RESET)
    {
        if (++t > 200000U) goto fail;
    }

    for (i = 0; i < 5; i++)
    {
        b[i] = ReadByte();
    }

    taskEXIT_CRITICAL();

    if ((uint8_t)(b[0] + b[1] + b[2] + b[3]) != b[4]) return 1;
    *humi = b[0];
    *temp = b[2];
    return 0;

fail:
    taskEXIT_CRITICAL();
    return 2;
}

/* 每 50ms 被主任务调度一次，约每 2s 采集一次，收到 T 命令立即采集 */
void DHT_Task(void *argument)
{
    (void)argument;
    uint8_t temp, humi, ret;
    static uint16_t cnt = 0;

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    ModeIn();
    vTaskDelay(pdMS_TO_TICKS(1000));

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (g_dhtReadNow || (++cnt >= 40U))
        {
            cnt = 0;
            g_dhtReadNow = 0U;
            ret = DHT11_Read(&temp, &humi);
            if (ret == 0U)
            {
                USART_Printf("Temp: %d C, Humi: %d %%\r\n", temp, humi);
            }
            else
            {
                USART_Printf("DHT11 Error(%d)\r\n", ret);
            }
        }
    }
}
