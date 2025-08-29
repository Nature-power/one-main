#include "relay.h"
void relay_init(void){
    relay_clk_enable ;
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = relay_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(relay_port, &GPIO_InitStructure);
    GPIO_SetBits(relay_port, relay_pin);    //Ä¬ÈÏ´ò¿ª
}
void realy_swich(uint8_t vlaue){
    if(vlaue == 1){
        GPIO_SetBits(relay_port, relay_pin);
    }else{
        GPIO_ResetBits(relay_port, relay_pin);
    }
}