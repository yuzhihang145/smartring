#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* ==================== 引脚定义（Blue Pill / STM32F103C8T6） ==================== */
/* 板载 LED：PC13，低电平点亮 */
#define LED_GPIO_PORT                 GPIOC
#define LED_GPIO_PIN                  GPIO_PIN_13
#define LED_ON_STATE                  GPIO_PIN_RESET
#define LED_OFF_STATE                 GPIO_PIN_SET

/* 有源蜂鸣器模块：PB12，高电平响（低电平触发的模块请改下面的电平） */
#define BEEP_GPIO_PORT                GPIOB
#define BEEP_GPIO_PIN                 GPIO_PIN_12
#define BEEP_ON_STATE                 GPIO_PIN_SET
#define BEEP_OFF_STATE                GPIO_PIN_RESET

/* 独立按键：PA0，按下为高（内部下拉） */
#define KEY_GPIO_PORT                 GPIOA
#define KEY_GPIO_PIN                  GPIO_PIN_0
#define KEY_PRESSED_STATE             GPIO_PIN_SET

/* DHT11 数据线：PA1（需外接 4.7k 上拉电阻） */
#define DHT11_GPIO_PORT               GPIOA
#define DHT11_GPIO_PIN                GPIO_PIN_1

/* ==================== 任务句柄 ==================== */
extern TaskHandle_t g_ledTaskHandle;
extern TaskHandle_t g_beepTaskHandle;
extern TaskHandle_t g_keyTaskHandle;
extern TaskHandle_t g_usartTaskHandle;
extern TaskHandle_t g_dhtTaskHandle;

/* ==================== 队列句柄 ==================== */
/* Key  -> Beep  ：按键事件（uint8_t，1 表示按键按下） */
extern QueueHandle_t g_keyQueue;
/* DHT11-> USART ：温湿度数据（DHT11_Data_t） */
extern QueueHandle_t g_dhtQueue;
/* ISR  -> USART ：串口接收到的单个字节（uint8_t） */
extern QueueHandle_t g_uartRxQueue;

/* ==================== 数据类型 ==================== */
typedef struct
{
    uint8_t humidity_int;   /* 湿度整数部分 */
    uint8_t humidity_dec;   /* 湿度小数部分（DHT11 通常为 0） */
    uint8_t temp_int;       /* 温度整数部分 */
    uint8_t temp_dec;       /* 温度小数部分 */
    uint8_t checksum;       /* 校验和 */
    uint8_t valid;          /* 1 = 校验通过 */
} DHT11_Data_t;

typedef enum
{
    LED_MODE_BLINK = 0,     /* 周期闪烁 */
    LED_MODE_ON,            /* 常亮 */
    LED_MODE_OFF,           /* 常灭 */
} LedMode_t;

/* 发给 LED 任务的通知值（命令） */
#define NOTIFY_LED_BLINK    0x01U
#define NOTIFY_LED_ON       0x02U
#define NOTIFY_LED_OFF      0x03U
/* 发给 DHT11 任务的通知值：任意非 0 表示立即采集一次 */
#define NOTIFY_DHT_READ_NOW 0x01U

/* ==================== 全局初始化函数 ==================== */
void App_InitQueues(void);
void App_CreateTasks(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_CONFIG_H */
