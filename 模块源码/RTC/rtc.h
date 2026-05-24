#ifndef __RTC_H
#define __RTC_H


#include "stm32f4xx.h"
#include "delay.h"


#define HOURS 	19
#define MINUTES 10
#define SECONDS 00
#define YEAR	25
#define MONTH	5
#define DATE 	8
#define WEEKDAY	4

void Rtc_Init(void);
void Get_TIME(void);
void RTC_Alarm_AInit(void);
void RTC_Alarm_BInit(void);
void Reset_Rtc_Init(uint8_t hours, uint8_t minutes, uint8_t seconds, uint8_t year, uint8_t month, uint8_t date, uint8_t weekend);
void Reset_Time_Rtc_Init(uint8_t hours, uint8_t minutes, uint8_t seconds);
#endif


