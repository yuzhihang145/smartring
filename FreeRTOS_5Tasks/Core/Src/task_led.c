/**
  ******************************************************************************
  * @file           : task_led.c
  * @brief          : LED 任务：默认 500ms 闪烁，接收任务通知切换亮/灭/闪烁
  ******************************************************************************
  */
#include "app_config.h"
#include "task_led.h"

void LED_Task(void *argument)
{
    (void)argument;

    LedMode_t mode = LED_MODE_BLINK;
    uint8_t tick = 0;   /* 100ms 节拍计数 */

    for (;;)
    {
        uint32_t notifyValue = 0;

        /* 每 100ms 检查一次任务通知（串口命令可切换 LED 模式） */
        if (xTaskNotifyWait(0x00, 0xFFFFFFFF, &notifyValue, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            switch (notifyValue)
            {
                case NOTIFY_LED_BLINK: mode = LED_MODE_BLINK; break;
                case NOTIFY_LED_ON:    mode = LED_MODE_ON;    break;
                case NOTIFY_LED_OFF:   mode = LED_MODE_OFF;   break;
                default: break;
            }
        }

        switch (mode)
        {
            case LED_MODE_BLINK:
                if (++tick >= 5)          /* 100ms × 5 = 500ms 翻转一次 */
                {
                    HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
                    tick = 0;
                }
                break;

            case LED_MODE_ON:
                HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, LED_ON_STATE);
                tick = 0;
                break;

            case LED_MODE_OFF:
                HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, LED_OFF_STATE);
                tick = 0;
                break;

            default:
                mode = LED_MODE_BLINK;
                break;
        }
    }
}
