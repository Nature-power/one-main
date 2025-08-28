#include "MyTask.h"

SemaphoreHandle_t xSemaphore_MyI2C;
TaskHandle_t ReadLuxTask_Handle, ReadTempAndHumTask_Handle, StartTask_Handle;
QueueHandle_t xQueue_Lux, xQueue_TempAndHum, xQueue_Messege;

void start_task(void *pvParameters)
{
    taskENTER_CRITICAL(); // 临界区开始
    // 创建消息队列
    xQueue_Lux = xQueueCreate(1, sizeof(float));
    xQueue_TempAndHum = xQueueCreate(1, sizeof(float) * 2);
    xQueue_Messege = xQueueCreate(1, sizeof(float) * 3);
    // 创建信号量
    xSemaphore_MyI2C = xSemaphoreCreateBinary();
    xSemaphoreGive(xSemaphore_MyI2C);

    xTaskCreate(ReadLuxTask, "ReadLuxTask", STK_SIZE, NULL, MID_PRIORITY, &ReadLuxTask_Handle);
    xTaskCreate(ReadTemAndHumTask, "ReadTemAndHumTask", STK_SIZE, NULL, HIGH_PRIORITY, &ReadTempAndHumTask_Handle);
    xTaskCreate(GetMessege, "GetMessege", STK_SIZE, NULL, MID_PRIORITY, NULL);
    xTaskCreate(SendMessege, "SendMessege", STK_SIZE, NULL, MID_PRIORITY, NULL);
    vTaskDelete(StartTask_Handle);    
    taskEXIT_CRITICAL(); // 临界区结束
}

/*
读取温度、湿度，考虑到它读取需要精准的延时函数，所以配比高优先级，并使用vTaskDelay进行阻塞
*/
void ReadCurrentAndVoltageTask(void *pvParameters)
{
    float messege[3];
    while (1)
    {
        // messege[0] = GetCurrent();
        // messege[1] = GetVoltage();
        // xQueueSend(xQueue_Messege, messege, portMAX_DELAY);
        vTaskDelay(500);
    }
}
void ReadTemAndHumTask(void *pvParameters)
{
    float *data;


    while (1)
    {
        DHT11_Rec_Data();
        data=(float *)rec_data;
        // USART1_Send(rec_data, 4);
        xQueueSend(xQueue_TempAndHum, data, portMAX_DELAY);
        vTaskDelay(500);
        // delay_ms(1000);
    }
}

// 读取光照强度，使用i2c
void ReadLuxTask(void *pvParameters)
{
    float lux_value;
    uint8_t Buff[2];
    uint16_t data;
    // 发送测量指令并读取
    uint8_t power=BH1750_ORDER_POWER;
    uint8_t measurement = BH1750_ORDER_MEASUREMENT;
    while (1)
    {
        // 通过xSemaphore_MyI2C信号避免冲突     已在MyI2C内部处理
        // xSemaphoreTake(xSemaphore_MyI2C, portMAX_DELAY);
        MyI2C_Write(BH1750_ADDRESS, &power, 1);
        MyI2C_Write(BH1750_ADDRESS, &measurement, 1);

        // 通过xSemaphore_MyI2C信号避免冲突     已在MyI2C内部处理
        // xSemaphoreGive(xSemaphore_MyI2C);
        vTaskDelay(19);
        // delay_ms(19);
        // 通过xSemaphore_MyI2C信号避免冲突     已在MyI2C内部处理
        // xSemaphoreTake(xSemaphore_MyI2C, portMAX_DELAY);
        MyI2c_Read(BH1750_ADDRESS, Buff, 2);
        // 通过xSemaphore_MyI2C信号避免冲突     已在MyI2C内部处理
        // xSemaphoreGive(xSemaphore_MyI2C);

        //数据处理
        data = Buff[0];
        data <<= 8;
        data |= Buff[1];
        lux_value = data * BH1750_RESOLUTION / 1.2;
        xQueueSend(xQueue_Lux, &lux_value,portMAX_DELAY);
        vTaskDelay(500);
    }
}

/*
获取lux，temp，hum的消息队列并打包数据

待优化:如果有一个传感器任务出问题，则该任务会一直阻塞，无法继续执行
*/
void GetMessege(void *pvParameters)
{
    float messege[3];

    while (1)
    {
        xQueueReceive(xQueue_Lux, messege, portMAX_DELAY);
        xQueueReceive(xQueue_TempAndHum, &messege[1], portMAX_DELAY);
        xQueueSend(xQueue_Messege, messege, portMAX_DELAY);
    }
}
/*
发送messege，并延时1000ms
*/
void SendMessege(void *pvParameters)
{
    while (1)
    {
        float messege[3];
        xQueueReceive(xQueue_Messege, messege, portMAX_DELAY);
        //包头
        USART1_SendString("start");
        USART1_Send((uint8_t *)messege, 12);
        USART1_SendString("end");
        vTaskDelay(1000);
    }
}
