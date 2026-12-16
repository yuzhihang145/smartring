#include "app_config.h"
#include "task_led.h"
#include "task_beep.h"
#include "task_key.h"
#include "task_usart.h"
#include "task_dht11.h"

TaskHandle_t g_ledTaskHandle, g_beepTaskHandle, g_keyTaskHandle;
TaskHandle_t g_usartTaskHandle, g_dhtTaskHandle, g_mainTaskHandle;
QueueHandle_t g_keyQueue, g_uartRxQueue;

volatile uint8_t g_ledMode = 0;
volatile uint8_t g_dhtReadNow = 0;

void App_InitQueues(void)
{
    g_keyQueue = xQueueCreate(8, sizeof(uint8_t));
    g_uartRxQueue = xQueueCreate(16, sizeof(uint8_t));
    configASSERT(g_keyQueue);
    configASSERT(g_uartRxQueue);
}

/* 主任务：10ms 时间片轮转，逐个唤醒子任务 */
static void Main_Task(void *argument)
{
    (void)argument;
    for (;;)
    {
        xTaskNotifyGive(g_ledTaskHandle);
        vTaskDelay(pdMS_TO_TICKS(TIME_SLICE_MS));
        xTaskNotifyGive(g_beepTaskHandle);
        vTaskDelay(pdMS_TO_TICKS(TIME_SLICE_MS));
        xTaskNotifyGive(g_keyTaskHandle);
        vTaskDelay(pdMS_TO_TICKS(TIME_SLICE_MS));
        xTaskNotifyGive(g_usartTaskHandle);
        vTaskDelay(pdMS_TO_TICKS(TIME_SLICE_MS));
        xTaskNotifyGive(g_dhtTaskHandle);
        vTaskDelay(pdMS_TO_TICKS(TIME_SLICE_MS));
    }
}

void App_CreateTasks(void)
{
    xTaskCreate(LED_Task,   "LED",   128, NULL, 2, &g_ledTaskHandle);
    xTaskCreate(BEEP_Task,  "BEEP",  128, NULL, 2, &g_beepTaskHandle);
    xTaskCreate(KEY_Task,   "KEY",   128, NULL, 2, &g_keyTaskHandle);
    xTaskCreate(USART_Task, "USART", 192, NULL, 3, &g_usartTaskHandle);
    xTaskCreate(DHT_Task,   "DHT11", 192, NULL, 2, &g_dhtTaskHandle);
    xTaskCreate(Main_Task,  "MAIN",  128, NULL, 4, &g_mainTaskHandle);
}

void vApplicationTickHook(void)
{
    HAL_IncTick();
}

void vAssertCalled(const char *file, unsigned long line)
{
    (void)file;
    (void)line;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    USART_SendString("\r\n[FATAL] Stack overflow: ");
    USART_SendString(pcTaskName);
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationMallocFailedHook(void)
{
    USART_SendString("\r\n[FATAL] Malloc failed\r\n");
    taskDISABLE_INTERRUPTS();
    for (;;);
}
