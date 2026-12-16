/**
  ******************************************************************************
  * @file           : task_usart.c
  * @brief          : USART 任务：
  *                    1) 从 g_uartRxQueue 取字节组帧并解析命令
  *                    2) 从 g_dhtQueue 取温湿度数据并打印
  *                    3) 串口中断回调把接收到的字节送入队列
  ******************************************************************************
  */
#include "app_config.h"
#include "task_usart.h"
#include "task_beep.h"
#include "task_dht11.h"

#include <stdio.h>
#include <string.h>

/* 中断中接收到的单字节，由 HAL_UART_RxCpltCallback 写入队列 */
static uint8_t s_rxByte = 0;

/* LED 当前模式，供串口命令循环切换使用 */
static LedMode_t s_ledMode = LED_MODE_BLINK;

/* ==================== 发送函数 ==================== */
void USART_SendString(const char *str)
{
    if (str == NULL) return;
    HAL_UART_Transmit(&huart1, (uint8_t *)str, (uint16_t)strlen(str), 1000);
}

void USART_Printf(const char *fmt, ...)
{
    char buf[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    USART_SendString(buf);
}

/* ==================== 命令处理 ==================== */
static void USART_PrintHelp(void)
{
    USART_SendString("\r\n--- Command List ---\r\n");
    USART_SendString("  H : show this help\r\n");
    USART_SendString("  L : switch LED mode (blink -> on -> off)\r\n");
    USART_SendString("  B : beep once (300ms)\r\n");
    USART_SendString("  T : read DHT11 now\r\n");
    USART_SendString("  K : simulate a key press\r\n");
    USART_SendString("---------------------\r\n");
}

static void USART_ProcessCommand(char *cmd)
{
    switch (cmd[0])
    {
        case 'H':
        case 'h':
            USART_PrintHelp();
            break;

        case 'L':
        case 'l':
            s_ledMode = (LedMode_t)((s_ledMode + 1) % 3);
            switch (s_ledMode)
            {
                case LED_MODE_BLINK:
                    xTaskNotify(g_ledTaskHandle, NOTIFY_LED_BLINK, eSetValueWithOverwrite);
                    USART_SendString("[CMD] LED -> BLINK\r\n");
                    break;
                case LED_MODE_ON:
                    xTaskNotify(g_ledTaskHandle, NOTIFY_LED_ON, eSetValueWithOverwrite);
                    USART_SendString("[CMD] LED -> ON\r\n");
                    break;
                default:
                    xTaskNotify(g_ledTaskHandle, NOTIFY_LED_OFF, eSetValueWithOverwrite);
                    USART_SendString("[CMD] LED -> OFF\r\n");
                    break;
            }
            break;

        case 'B':
        case 'b':
            Beep_BeepMs(300);
            USART_SendString("[CMD] BEEP 300ms\r\n");
            break;

        case 'T':
        case 't':
            xTaskNotify(g_dhtTaskHandle, NOTIFY_DHT_READ_NOW, eSetValueWithOverwrite);
            USART_SendString("[CMD] DHT11 read requested\r\n");
            break;

        case 'K':
        case 'k':
        {
            uint8_t evt = 1;
            xQueueSend(g_keyQueue, &evt, 0);
            USART_SendString("[CMD] key event injected\r\n");
            break;
        }

        default:
            USART_Printf("[CMD] Unknown: %s (input H for help)\r\n", cmd);
            break;
    }
}

/* ==================== USART 任务 ==================== */
void USART_Task(void *argument)
{
    (void)argument;

    char line[64];
    uint8_t idx = 0;

    /* 开启串口接收中断（每次收 1 字节） */
    HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);

    for (;;)
    {
        uint8_t ch = 0;

        /* 1. 处理串口接收字节，按 \r 或 \n 组帧 */
        if (xQueueReceive(g_uartRxQueue, &ch, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            if (ch == '\r' || ch == '\n')
            {
                if (idx > 0)
                {
                    line[idx] = '\0';
                    USART_ProcessCommand(line);
                    idx = 0;
                }
            }
            else if (idx < (sizeof(line) - 1))
            {
                line[idx++] = (char)ch;
            }
            else
            {
                idx = 0;   /* 超长帧丢弃 */
            }
        }

        /* 2. 处理 DHT11 任务发来的温湿度数据 */
        DHT11_Data_t data;
        if (xQueueReceive(g_dhtQueue, &data, 0) == pdTRUE)
        {
            if (data.valid)
            {
                USART_Printf("[DHT11] Temp = %d.%d C, Hum = %d.%d %%\r\n",
                             data.temp_int, data.temp_dec,
                             data.humidity_int, data.humidity_dec);
            }
            else
            {
                USART_SendString("[DHT11] Checksum error, data ignored\r\n");
            }
        }
    }
}

/* ==================== 串口接收完成回调（中断上下文） ==================== */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        /* 中断中必须使用 FromISR 版本的 API */
        xQueueSendFromISR(g_uartRxQueue, &s_rxByte, &xHigherPriorityTaskWoken);

        /* 重新开启下一次接收 */
        HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);

        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
