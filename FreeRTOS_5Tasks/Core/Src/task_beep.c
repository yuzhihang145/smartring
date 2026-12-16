#include "app_config.h"
#include "task_beep.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* ==================== 底层控制 ==================== */
void Beep_On(void)
{
    HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_GPIO_PIN, BEEP_ON_STATE);
}

void Beep_Off(void)
{
    HAL_GPIO_WritePin(BEEP_GPIO_PORT, BEEP_GPIO_PIN, BEEP_OFF_STATE);
}

/* 注意：内部使用 vTaskDelay，只能在任务上下文调用，不能在中断中调用 */
void Beep_BeepMs(uint32_t ms)
{
    Beep_On();
    vTaskDelay(pdMS_TO_TICKS(ms));
    Beep_Off();
}

/* ==================== BEEP 任务 ==================== */
/* 阻塞等待 KEY 任务发来的按键事件：短按响 100ms，长按响 500ms */
void BEEP_Task(void *argument)
{
    (void)argument;
    uint8_t keyEvent = 0;

    Beep_Off();

    for (;;)
    {
        if (xQueueReceive(g_keyQueue, &keyEvent, portMAX_DELAY) == pdTRUE)
        {
            if (keyEvent == 1)
            {
                Beep_BeepMs(100);   /* 短按 */
            }
            else if (keyEvent == 2)
            {
                Beep_BeepMs(500);   /* 长按 */
            }
        }
    }
}
