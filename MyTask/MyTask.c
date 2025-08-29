#include "MyTask.h"

SemaphoreHandle_t xSemaphore_MyI2C, xSemaphore_Usart1;
TaskHandle_t ReadLuxTask_Handle, ReadTempAndHumTask_Handle, StartTask_Handle;
QueueHandle_t xQueue_Lux, xQueue_TempAndHum, xQueue_Messege, xQueue_CurrentAndVoltage, xQueue_Usart1;

void start_task(void *pvParameters)
{
    taskENTER_CRITICAL(); // 临界区开始
    // 创建消息队列
    xQueue_Lux = xQueueCreate(1, sizeof(float));
    xQueue_TempAndHum = xQueueCreate(1, sizeof(float) * 2);
    xQueue_CurrentAndVoltage = xQueueCreate(1, sizeof(float) * 2);
    xQueue_Usart1 = xQueueCreate(1, sizeof(uint8_t *));
    xQueue_Messege = xQueueCreate(1, sizeof(float) * 5);
    // 创建信号量
    xSemaphore_MyI2C = xSemaphoreCreateBinary();
    xSemaphore_Usart1= xSemaphoreCreateBinary();
    xSemaphoreGive(xSemaphore_MyI2C);

    xTaskCreate(ReadTemAndHumTask, "ReadTemAndHumTask", STK_SIZE, NULL, HIGH_PRIORITY, &ReadTempAndHumTask_Handle);
    xTaskCreate(ReadLuxTask, "ReadLuxTask", STK_SIZE, NULL, MID_PRIORITY, &ReadLuxTask_Handle);
    xTaskCreate(ReadCurrentAndVoltageTask, "ReadCurrentAndVoltageTask", STK_SIZE, NULL, MID_PRIORITY, NULL);
    xTaskCreate(GetMessege, "GetMessege", STK_SIZE, NULL, MID_PRIORITY, NULL);
    xTaskCreate(SendMessege, "SendMessege", STK_SIZE, NULL, MID_PRIORITY, NULL);
    vTaskDelete(StartTask_Handle);
    taskEXIT_CRITICAL(); // 临界区结束
}
void ReadCurrentAndVoltageTask(void *pvParameters)
{
    float messege[2];
    while (1)
    {
        INA219_GetCurrent_uA(&messege[0]);
        INA219_GetBusVoltage_mV(&messege[1]);
        xQueueSend(xQueue_CurrentAndVoltage, messege, portMAX_DELAY);
        vTaskDelay(500);
    }
}
/*
读取温度、湿度，考虑到它读取需要精准的延时函数，所以配比高优先级，并使用vTaskDelay进行阻塞
*/
void ReadTemAndHumTask(void *pvParameters)
{
    float *data;

    while (1)
    {
        DHT11_Rec_Data();
        data = (float *)rec_data;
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
    uint8_t power = BH1750_ORDER_POWER;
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

        // 数据处理
        data = Buff[0];
        data <<= 8;
        data |= Buff[1];
        lux_value = data * BH1750_RESOLUTION / 1.2;
        xQueueSend(xQueue_Lux, &lux_value, portMAX_DELAY);
        vTaskDelay(500);
    }
}

/*
获取lux，temp，hum的消息队列并打包数据

待优化:如果有一个传感器任务出问题，则该任务会一直阻塞，无法继续执行
*/
void GetMessege(void *pvParameters)
{
    float messege[5];

    while (1)
    {
        xQueueReceive(xQueue_Lux, messege, portMAX_DELAY);
        xQueueReceive(xQueue_TempAndHum, &messege[1], portMAX_DELAY);
        xQueueReceive(xQueue_CurrentAndVoltage, &messege[3], portMAX_DELAY);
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
        float messege[5];
        xQueueReceive(xQueue_Messege, messege, portMAX_DELAY);
        // 包头
        USART1_SendString("start");
        USART1_Send((uint8_t *)messege, 20);
        USART1_SendString("end");
        vTaskDelay(1000);
    }
}

void Recevie_Usart1(void *pvParameters)
{
    uint8_t* Usart1_Buff;
    while (1)
    {

        xSemaphoreTake(xSemaphore_Usart1, portMAX_DELAY);
        switch (order)
        {
        case 0x01: // 点亮rgb灯,数据为R,G,B
            xQueueReceive(xQueue_Usart1, Usart1_Buff, portMAX_DELAY);
            RGB_Set(Usart1_Buff[0], Usart1_Buff[1], Usart1_Buff[2]);
            break;
        case 0x02: // 开关继电器
            xQueueReceive(xQueue_Usart1, Usart1_Buff, portMAX_DELAY);
            relay_switch(*Usart1_Buff);
            break;
        // 关闭继电器的函数
        // case 0x03:       //用于扩展
        //     break;
        default:
            break;
        }
    }
}
