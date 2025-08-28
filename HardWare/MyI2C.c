/*
使用资源B10，B11
MyI2C使用信号量去避免多个任务同时访问I2C
*/
#include "MyI2C.h"
extern SemaphoreHandle_t xSemaphore_MyI2C;
void MyI2C_W_CLK(uint8_t BitValue)
{
    GPIO_WriteBit(I2C_Pport, I2C_SCL, (BitAction)BitValue);
    delay_us(10);
}
void MyI2C_W_SDA(uint8_t BitValue)
{
    GPIO_WriteBit(I2C_Pport, I2C_SDA, (BitAction)BitValue);
    delay_us(10);
}
uint8_t MyI2C_R_SDA(void)
{
    uint8_t BitValue;
    BitValue = GPIO_ReadInputDataBit(I2C_Pport, I2C_SDA);
    delay_us(10);
    return BitValue;
}
void MyI2C_Init(void)
{
    
    //start_task里面也创建了信号量记得优化
    xSemaphore_MyI2C = xSemaphoreCreateBinary();
    xSemaphoreGive(xSemaphore_MyI2C);



    I2C_GPIO_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Pin = I2C_SCL | I2C_SDA;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_Pport, &GPIO_InitStructure);
    GPIO_SetBits(I2C_Pport, I2C_SCL | I2C_SDA);
}

void MyI2C_Start(void)
{
    MyI2C_W_CLK(1);
    MyI2C_W_SDA(1);
    MyI2C_W_SDA(0);
    MyI2C_W_CLK(0);
}
void MyI2C_Stop(void)
{
    MyI2C_W_SDA(0);
    MyI2C_W_CLK(1);
    MyI2C_W_SDA(1);
}
void MyI2C_SendByte(uint8_t Byte)
{

    for (uint8_t i = 0; i < 8; i++)
    {
        MyI2C_W_SDA(Byte & (0x80 >> i));
        MyI2C_W_CLK(1);
        MyI2C_W_CLK(0);
    }
}
uint8_t MyI2C_ReceiveByte(void)

{
    uint8_t Byte = 0;
    MyI2C_W_SDA(1);
    for (uint8_t i = 0; i < 8; i++)
    {
        MyI2C_W_CLK(1);
        if (MyI2C_R_SDA())
        {
            Byte |= (0x80 >> i);
        }
        MyI2C_W_CLK(0);
    }
    return Byte;
}
void MyI2C_SendAck(uint8_t AckBit)
{

    MyI2C_W_SDA(AckBit);
    MyI2C_W_CLK(1);
    MyI2C_W_CLK(0);
}
uint8_t MyI2C_ReceiveAck(void)

{
    uint8_t AckBit = 0;
    MyI2C_W_SDA(1);

    MyI2C_W_CLK(1);
    AckBit = MyI2C_R_SDA();
    MyI2C_W_CLK(0);

    return AckBit;
}

/*
 将addr 和 w/r合并
 */
uint8_t MyI2C_ADDWR(uint8_t addr, uint8_t w_r)
{
    if (w_r == 1)
        return ((addr << 1) | 0x01);
    else
        return (addr << 1);
}

uint8_t MyI2C_Write(uint8_t addr, uint8_t *data, uint16_t len)
{

    xSemaphoreTake(xSemaphore_MyI2C, portMAX_DELAY);
    MyI2C_Start();
    MyI2C_SendByte(MyI2C_ADDWR(addr, MyI2C_WRITE));
    if (MyI2C_ReceiveAck())
    {
        MyI2C_Stop();    xSemaphoreGive(xSemaphore_MyI2C);
        return 0;
    }
    for (uint16_t i = 0; i < len; i++)
    {
        MyI2C_SendByte(data[i]);
        if (MyI2C_ReceiveAck())
        {
            MyI2C_Stop();    xSemaphoreGive(xSemaphore_MyI2C);
            return 0;
        }
    }
    MyI2C_Stop();
    xSemaphoreGive(xSemaphore_MyI2C);
    return 1;
}
uint8_t MyI2c_Read(uint8_t addr, uint8_t *data, uint16_t len)
{
    xSemaphoreTake(xSemaphore_MyI2C, portMAX_DELAY);
    MyI2C_Start();
    MyI2C_SendByte(MyI2C_ADDWR(addr, MyI2C_READ));
    if (MyI2C_ReceiveAck())
    {
        MyI2C_Stop();    xSemaphoreGive(xSemaphore_MyI2C);
        return 0;
    }
    for (uint16_t i = 0; i < len; i++)
    {
        data[i] = MyI2C_ReceiveByte();    xSemaphoreGive(xSemaphore_MyI2C);
        MyI2C_SendAck(i != len - 1 ? 0 : 1);
    }
    MyI2C_Stop();
    xSemaphoreGive(xSemaphore_MyI2C);
    return 1;
}
/**
 * @brief 通过I2C读取指定设备寄存器的数据
 * @param addr I2C设备地址
 * @param regAddr 要读取的寄存器地址
 * @param data 用于存储读取数据的缓冲区指针
 * @param len 要读取的数据长度
 * @return 读取成功返回1，失败返回0
 */
uint8_t MyI2C_ReadReg(uint8_t addr, uint8_t regAddr, uint8_t *data, uint16_t len)
{
    /* 获取I2C总线访问权限 */


    /* 先写入要读取的寄存器地址 */
    if (!MyI2C_Write(addr, &regAddr, 1))
    {    
        return 0;
    }

    /* 从指定寄存器读取数据 */
    if (!MyI2c_Read(addr, data, len))
    {    
        return 0;
    }

    /* 释放I2C总线访问权限 */


    return 1;
}
// uint8_t MyI2C_ReadReg(uint8_t addr, uint8_t regAddr, uint8_t *data, uint16_t len)
// {
//     xSemaphoreTake(xSemaphore_MyI2C, portMAX_DELAY);
//     if (!MyI2C_Write(addr, &regAddr, 1))
//     {
//         return 0;
//     }
//     if (!MyI2c_Read(addr, data, len))
//     {
//         return 0;
//     }
//     xSemaphoreGive(xSemaphore_MyI2C);
//     return 1;
// }
