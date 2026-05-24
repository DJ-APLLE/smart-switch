#ifndef __USART_H
#define __USART_H

#include "stm32f4xx.h"
#include "sys.h"

void Usart1_Init(uint32_t myBaudRate);
void usart1_send_bytes(uint8_t *pbuf,uint32_t len);

#endif
