#include "app_config.h"
#include "task_key.h"

/* 每 50ms 被主任务调度一次；非阻塞边沿检测 + 计时 */
void KEY_Task(void *argument)
{
    (void)argument;
    static uint8_t last = 0U;
    static uint8_t debounce = 0U;
    static uint16_t holdMs = 0U;
    uint8_t cur, ev;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        cur = (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == KEY_PRESSED) ? 1U : 0U;

        if (cur == last)
        {
            if (debounce < 2U) debounce++;
        }
        else
        {
            debounce = 0U;
            last = cur;
        }

        if (cur == 1U)
        {
            if (holdMs < 1500U) holdMs += 50U;
        }
        else if (last == 0U && debounce >= 2U && holdMs >= 50U)
        {
            ev = (holdMs >= 1000U) ? 2U : 1U;   /* 长按 / 短按 */
            xQueueSend(g_keyQueue, &ev, 0);
            holdMs = 0U;
        }
    }
}
