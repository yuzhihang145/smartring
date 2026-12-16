#ifndef __TASK_DHT11_H
#define __TASK_DHT11_H

#include <stdint.h>

uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi);
void DHT_Task(void *argument);

#endif
