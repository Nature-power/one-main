#include "usart1.h"
uint8_t order;
BaseType_t xHigherPriorityTaskWoken_order, xHigherPriorityTaskWoken_data;
// RingBuffer Usart1_RxBuffer;
uint8_t Usart1_RxFlag, RGB[3], relay; // Usart1_RxFlag接收标志位，RGB保存rgb灯的参数，
                                      // 并以指针的传给xQueue_Usart1中，relay保存继电器的参数，并以指针的传给xQueue_Usart1中

extern SemaphoreHandle_t xSemaphore_Usart1;
extern QueueHandle_t xQueue_Usart1;
static uint8_t i, Usart1_RxBuffer[5]; // 读取的数据索引

//////////////////////////////////////////////////////////////
/*
数据缓冲区(队列)相关函数
*/
/// @brief 向缓冲区中添加一个数据
/// @param data
// void USART1_RxEnqueue(uint8_t data)
// {
//     uint16_t next_head = (Usart1_RxBuffer.head + 1) % RX_BUFFER_SIZE;

//     if (next_head != Usart1_RxBuffer.tail)
//     { // 如果队列未满
//         Usart1_RxBuffer.buffer[Usart1_RxBuffer.head] = data;
//         Usart1_RxBuffer.head = next_head;
//     }
//     // 否则队列满，丢弃新数据
// }

// /// @brief 从缓冲区中取出一个数据
// /// @param
// /// @return
// uint8_t USART1_RxDequeue(void)
// {
//     if (Usart1_RxBuffer.head == Usart1_RxBuffer.tail)
//     {
//         return 0; // 队列为空
//     }

//     uint8_t data = Usart1_RxBuffer.buffer[Usart1_RxBuffer.tail];
//     Usart1_RxBuffer.tail = (Usart1_RxBuffer.tail + 1) % RX_BUFFER_SIZE;
//     return data;
// }
// uint8_t USART1_RxQueueIsEmpty(void)
// {
//     return (Usart1_RxBuffer.head == Usart1_RxBuffer.tail);
// }

////////////////////////////////////////////////////////////////
void USART1_Init(u32 bound)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = bound;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_InitStructure);
    USART_Cmd(USART1, ENABLE);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}

void USART1_SendByte(uint8_t byte)
{
    USART_SendData(USART1, byte);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
        ;
}
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
    {

        if (order == 0)
        {
            order = USART_ReceiveData(USART1);
            USART_ClearITPendingBit(USART1, USART_IT_RXNE);
            xSemaphoreGiveFromISR(xSemaphore_Usart1, &xHigherPriorityTaskWoken_order);
            portYIELD_FROM_ISR(xHigherPriorityTaskWoken_order);
        }
        else
        {
            switch (order)
            {
            case 0x01: // 读取RGB参数
                /* code */
                RGB[i] = USART_ReceiveData(USART1);
                if (i == 3)
                {
                    i = 0;
                    order = 0;
                    xQueueOverwriteFromISR(xQueue_Usart1, RGB, xHigherPriorityTaskWoken_data);
                    portYIELD_FROM_ISR(xHigherPriorityTaskWoken_data);
                }
                break;
            case 0x02: // 开关继电器
                relay = USART_ReceiveData(USART1);
                xQueueOverwriteFromISR(xQueue_Usart1, &relay, xHigherPriorityTaskWoken_data);
                portYIELD_FROM_ISR(xHigherPriorityTaskWoken_data);

                order = 0;

                break;
            // case 0x03:       //用于以后拓展  
            //     order = 0;
            //     break;
            default:
                USART_ClearITPendingBit(USART1, USART_IT_RXNE);
                break;
            }
        }
    }
}
//////////////////////////////////
/*
用freertos时候，不需要用下面的代码
*/
uint8_t Usart1_GetRxFlag(void)
{
    if (Usart1_RxFlag == 1)
    {
        Usart1_RxFlag = 0;
        return 1;
    }
    return 0;
}
uint8_t Usart1_GetRxData(void)
{
    return USART1_RxDequeue();
}
uint8_t USART1_ReceiveByte(void)
{
    if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == 1)
    {
        return USART_ReceiveData(USART1);
    }
    return 0;
}
//////////////////////////////////
void USART1_SendString(uint8_t *str)
{
    USART1_SendByte(0x40);
    while (*str)
    {
        USART1_SendByte(*str);
        str++;
    }
    USART1_SendByte(0x0D);
    USART1_SendByte(0x0A);
}
void USART1_Send(uint8_t *Data, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        USART1_SendByte(Data[i]);
    }
}