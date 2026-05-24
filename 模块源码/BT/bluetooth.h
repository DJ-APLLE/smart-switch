#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#include "stm32f4xx.h"

void Usart3_Init(uint32_t myBaudRate);
void usart3_send_str(const char *pbuf);
void Time2_Init(void);

void ble_set_config(void);
void BT_Control(volatile u8* cmd);
void JG_BT_Cmd(void);

#endif 

