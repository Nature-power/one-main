#ifndef __RELAY_H__
#define __RELAY_H__

#include "stm32f10x.h"
#define relay_port GPIOB
#define relay_pin GPIO_Pin_10
// #define relay_clk RCC_APB2Periph_GPIOB
#define relay_clk_enable RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE)

#endif

