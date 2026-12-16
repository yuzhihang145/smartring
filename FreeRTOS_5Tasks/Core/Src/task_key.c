/**
  ******************************************************************************
  * @file           : task_key.c
  * @brief          : KEY 任务：10ms 扫描按键，消抖并区分短按/长按，
  *                    通过队列 g_keyQueue 通知 BEEP 任务
  ******************************************************************************
  */
#include "app_config.h"
#include "task_key.h"

void KEY_Task(void *argument)
{
    (void)argument;
    uint8_t lastState = 0;

    for (;;)
    {
        uint8_t curState =
            (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN) == KEY_PRESSED_STATE) ? 1U : 0U;

        /* 检测按下沿 */
        if ((curState == 1U) && (lastState == 0U))
        {
            vTaskDelay(pdMS_TO_TICKS(20));   /* 消抖 */

            if (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN) == KEY_PRESSED_STATE)
            {
                uint32_t holdMs = 0;

                /* 统计按住时长，最长统计 1.5s */
                while ((HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN) == KEY_PRESSED_STATE)
                       && (holdMs < 1500U))
                {
                    vTaskDelay(pdMS_TO_TICKS(50));
                    holdMs += 50U;
                }

                /* 1 = 短按，2 = 长按（>= 1s） */
                uint8_t event = (holdMs >= 1000U) ? 2U : 1U;
                xQueueSend(g_keyQueue, &event, 0);
            }
        }

        lastState = curState;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
