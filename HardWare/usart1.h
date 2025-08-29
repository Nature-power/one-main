#ifndef __USART1_H__
#define __USART1_H__

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "queue.h"
#define RX_BUFFER_SIZE 128  // 接收缓冲区大小

typedef struct {
    uint8_t buffer[RX_BUFFER_SIZE];
    uint16_t head;  // 数据写入位置
    uint16_t tail;  //数据读取位置
} RingBuffer;
extern uint8_t order;
void USART1_Init(u32 bound);
void USART1_SendString(uint8_t *str);
void USART1_SendByte(uint8_t byte);
uint8_t USART1_ReceiveByte(void);
void USART1_Send(uint8_t *Data, uint16_t len);

#endif
