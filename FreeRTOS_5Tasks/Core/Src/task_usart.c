#include "app_config.h"
#include "task_usart.h"
#include <stdio.h>
#include <string.h>

static uint8_t s_rxByte = 0;
static char s_line[64];
static uint8_t s_idx = 0;

void USART_SendString(const char *s)
{
    if (s) HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 1000);
}

void USART_Printf(const char *fmt, ...)
{
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    USART_SendString(buf);
}

static void PrintHelp(void)
{
    USART_SendString("\r\n--- Commands ---\r\n");
    USART_SendString("  H : help\r\n");
    USART_SendString("  0 : RGB cycle   1: red  2: green  3: blue  4: off\r\n");
    USART_SendString("  B : beep 500ms\r\n");
    USART_SendString("  T : read DHT11 now (PE6)\r\n");
    USART_SendString("-----------------\r\n");
}

static void ParseCmd(char c)
{
    switch (c)
    {
        case 'H': case 'h': PrintHelp(); break;
        case '0': g_ledMode = 0U; break;
        case '1': case '2': case '3':
            g_ledMode = (uint8_t)(c - '0'); break;
        case '4': g_ledMode = 4U; break;
        case 'B': case 'b':
        {
            uint8_t ev = 2U;
            xQueueSend(g_keyQueue, &ev, 0);
            break;
        }
        case 'T': case 't': g_dhtReadNow = 1U; break;
        default: break;
    }
}

/* 每 50ms 被主任务调度一次，非阻塞处理接收字节 */
void USART_Task(void *argument)
{
    (void)argument;
    uint8_t ch;

    HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        while (xQueueReceive(g_uartRxQueue, &ch, 0) == pdTRUE)
        {
            if (ch == '\r' || ch == '\n')
            {
                if (s_idx > 0U)
                {
                    s_line[s_idx] = '\0';
                    ParseCmd(s_line[0]);
                    s_idx = 0U;
                }
            }
            else if (s_idx < (sizeof(s_line) - 1U))
            {
                s_line[s_idx++] = (char)ch;
            }
            else
            {
                s_idx = 0U;
            }
        }
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    BaseType_t woken = pdFALSE;
    if (huart->Instance == USART1)
    {
        xQueueSendFromISR(g_uartRxQueue, &s_rxByte, &woken);
        HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
        portYIELD_FROM_ISR(woken);
    }
}
