#ifndef __MY_TASK_H__
#define __MY_TASK_H__
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "DHT11Task.h"
#include "BH1750.h"
#include "INA219.h"
#include "MyI2C.h"
#include "RGB.h"
#include "usart1.h"
#include "relay.h"
#define STK_SIZE 128
#define HIGH_PRIORITY 3
#define MID_PRIORITY 2
#define LOW_PRIORITY 1
void ReadLuxTask(void *pvParameters);
void GetMessege(void *pvParameters);
void SendMessege(void *pvParameters);
void ReadTemAndHumTask(void *pvParameters);
void start_task(void *pvParameters);
void ReadCurrentAndVoltageTask(void *pvParameters);
#endif
