#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* 野火 STM32F103VET6 引脚 */
#define RGB_GPIO_PORT   GPIOB
#define LED_R_PIN       GPIO_PIN_5
#define LED_G_PIN       GPIO_PIN_0
#define LED_B_PIN       GPIO_PIN_1
#define LED_ON          GPIO_PIN_RESET
#define LED_OFF         GPIO_PIN_SET

#define BEEP_GPIO_PORT  GPIOA
#define BEEP_PIN        GPIO_PIN_8
#define BEEP_ON         GPIO_PIN_SET
#define BEEP_OFF        GPIO_PIN_RESET

#define KEY_GPIO_PORT   GPIOA
#define KEY_PIN         GPIO_PIN_0
#define KEY_PRESSED     GPIO_PIN_SET

#define DHT_GPIO_PORT   GPIOE
#define DHT_GPIO_PIN    GPIO_PIN_6
#define DHT_PIN         DHT_GPIO_PIN

#define TIME_SLICE_MS   10U

extern TaskHandle_t g_ledTaskHandle, g_beepTaskHandle, g_keyTaskHandle;
extern TaskHandle_t g_usartTaskHandle, g_dhtTaskHandle, g_mainTaskHandle;
extern QueueHandle_t g_keyQueue, g_uartRxQueue;

extern volatile uint8_t g_ledMode;
extern volatile uint8_t g_dhtReadNow;

void App_InitQueues(void);
void App_CreateTasks(void);

#ifdef __cplusplus
}
#endif

#endif
