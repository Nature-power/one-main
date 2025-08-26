#include "stm32f10x.h" // Device header
#include "FreeRTOS.h"
#include "task.h"
#include "usart1.h"
#include "MyTask.h"
// #include "DHT11Task.h"
#include "delay.h"
#include "BH1750.h"
// #include "queue.h"
// #include "RGB.h"
#include "MyTask.h"
extern SemaphoreHandle_t xSemaphore_MyI2C;
extern TaskHandle_t  StartTask_Handle;
int main()
{
    float lux_value_ptr;
    // xTaskCreate(myTask1, "Task1", 128, NULL, 2, NULL);
    SystemInit();
    delay_Init();
    USART1_Init(115200);
    BH1750_Init();
    xTaskCreate(start_task,"start_task",128,NULL,5,&StartTask_Handle);
    vTaskStartScheduler();
    while (1)
    {
    }
}
// extern TaskHandle_t myTaskHandler;
// if (myTaskHandler != NULL)
// {
//     vTaskDelete(myTaskHandler);
//     myTaskHandler = NULL;
// }
