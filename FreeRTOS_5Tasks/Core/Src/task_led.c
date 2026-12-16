#include "app_config.h"
#include "task_led.h"

/* 三色循环顺序：红 -> 绿 -> 蓝 */
static const uint16_t s_color[3] = {LED_R_PIN, LED_G_PIN, LED_B_PIN};

static void LED_AllOff(void)
{
    HAL_GPIO_WritePin(RGB_GPIO_PORT, LED_R_PIN | LED_G_PIN | LED_B_PIN, LED_OFF);
}

/* 每 50ms 被主任务调度一次 */
void LED_Task(void *argument)
{
    (void)argument;
    static uint8_t idx = 0;
    static uint8_t cnt = 0;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (g_ledMode == 0U)
        {
            if (++cnt >= 10U)              /* 10 * 50ms = 500ms 换色 */
            {
                cnt = 0;
                LED_AllOff();
                HAL_GPIO_WritePin(RGB_GPIO_PORT, s_color[idx], LED_ON);
                idx = (idx + 1U) % 3U;
            }
        }
        else
        {
            cnt = 0;
            LED_AllOff();
            if (g_ledMode <= 3U)
            {
                HAL_GPIO_WritePin(RGB_GPIO_PORT, s_color[g_ledMode - 1U], LED_ON);
            }
        }
    }
}
