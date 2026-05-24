#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f4xx.h"


//void Delay_Init(void);
//void delay_us(int nus);
//void delay_ms(int nms);
//void delay_s(int ns);

void delay_us(uint32_t nus);
void delay_ms(uint32_t nms);
void delay_s(uint32_t ns);
void delay_init_us(uint32_t us);
void delay_init_ms(uint32_t ms);

#endif
