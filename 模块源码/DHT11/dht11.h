#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f4xx.h"
#include "sys.h"
#include "delay.h"

#define TEMP_MAX 40
#define HUM_MAX 80

void Dht11_Init(void);
int Dht11_Start(void);
u8 Dht11_Recv_Byte(void);
extern volatile u8 *temp_and_hum_data;
/*************************************
函数说明：获取温湿度（带校验）
返回值：
成功：0，失败：-1
u8 *data：传入数组
**************************************/
int Dht11_Data(u8 *data);
u8 * Get_DHT11_Data(void);
void Show_TH_LCD(u8 * data);
void DHT_JG(u8 * data);

#endif
