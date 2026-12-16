#include "app_config.h"
#include "task_beep.h"

void Beep_On(void)  { HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_PIN, BEEP_ON); }
void Beep_Off(void) { HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_PIN, BEEP_OFF); }

/* 每 50ms 被主任务调度一次；剩余时间以调度次数计时 */
void BEEP_Task(void *argument)
{
    (void)argument;
    static uint8_t remain = 0;   /* 剩余响的调度次数 */
    uint8_t ev;

    Beep_Off();

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (remain > 0U)
        {
            remain--;
            Beep_On();
        }
        else
        {
            Beep_Off();
        }

        if (xQueueReceive(g_keyQueue, &ev, 0) == pdTRUE)
        {
            remain = (ev == 2U) ? 10U : 2U;   /* 长按 500ms / 短按 100ms */
        }
    }
}
