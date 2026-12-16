#include "app_config.h"
#include "task_led.h"
#include "task_beep.h"
#include "task_key.h"
#include "task_usart.h"
#include "task_dht11.h"
#include "task_usart.h"

/* ==================== 全局句柄定义 ==================== */
TaskHandle_t g_ledTaskHandle;
TaskHandle_t g_beepTaskHandle;
TaskHandle_t g_keyTaskHandle;
TaskHandle_t g_usartTaskHandle;
TaskHandle_t g_dhtTaskHandle;

QueueHandle_t g_keyQueue;
QueueHandle_t g_dhtQueue;
QueueHandle_t g_uartRxQueue;

/* ==================== 队列初始化 ==================== */
void App_InitQueues(void)
{
    /* 按键事件队列：容量 8，快速丢弃旧的按键事件 */
    g_keyQueue = xQueueCreate(8, sizeof(uint8_t));
    /* 温湿度队列：容量 4，DHT11 2s 一次，不会被覆盖 */
    g_dhtQueue = xQueueCreate(4, sizeof(DHT11_Data_t));
    /* 串口接收队列：容量 16，中断中写入，任务中读取 */
    g_uartRxQueue = xQueueCreate(16, sizeof(uint8_t));

    configASSERT(g_keyQueue);
    configASSERT(g_dhtQueue);
    configASSERT(g_uartRxQueue);
}

/* ==================== 任务创建 ==================== */
void App_CreateTasks(void)
{
    /* 任务名        函数            栈深   参数  优先级     句柄 */
    xTaskCreate(LED_Task,   "LED",    128, NULL, 2, &g_ledTaskHandle);
    xTaskCreate(BEEP_Task,  "BEEP",   128, NULL, 3, &g_beepTaskHandle);
    xTaskCreate(KEY_Task,   "KEY",    128, NULL, 3, &g_keyTaskHandle);
    xTaskCreate(USART_Task, "USART",  256, NULL, 4, &g_usartTaskHandle);
    xTaskCreate(DHT_Task,   "DHT11",  256, NULL, 2, &g_dhtTaskHandle);
}

/* ==================== Tick Hook：维持 HAL 时基 ==================== */
void vApplicationTickHook(void)
{
    HAL_IncTick();
}

/* ==================== 断言失败 ==================== */
void vAssertCalled(const char *file, unsigned long line)
{
    taskDISABLE_INTERRUPTS();
    /* 调试时在此处打断点，查看 file 与 line 定位失败的断言 */
    (void)file;
    (void)line;
    for (;;);
}

/* ==================== FreeRTOS 钩子函数 ==================== */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    /* 栈溢出：先打印任务名，再停机，便于定位（等待调试器查看 pcTaskName） */
    USART_SendString("\r\n[FATAL] Stack overflow in task: ");
    USART_SendString(pcTaskName);
    USART_SendString("\r\n");
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationMallocFailedHook(void)
{
    USART_SendString("\r\n[FATAL] Malloc failed!\r\n");
    taskDISABLE_INTERRUPTS();
    for (;;);
}
