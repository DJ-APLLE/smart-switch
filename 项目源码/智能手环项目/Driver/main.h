/**
  ******************************************************************************
  * @file    Project/STM32F4xx_StdPeriph_Templates/main.h 
  * @author  MCD Application Team
  * @version V1.8.1
  * @date    27-January-2022
  * @brief   Header for main.c module
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
  
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx.h"
#include <stdio.h>
#include "led.h"
//#include "key.h"
#include "delay.h"
//#include "tim.h"
#include "usart.h"
#include "string.h"
#include "dht11.h"
#include "tft.h"
#include "touch.h"
//#include "bmp.h"
#include "lcd_font.h"
#include "beep.h"
#include "bluetooth.h"
#include "FreeRTOS.h"
#include "task.h"
#include "my_tasks.h"
#include "semphr.h"
#include "tim.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_demo_widgets.h"
#include "event_groups.h"

volatile u8 *temp_and_hum_data;
//互斥锁
SemaphoreHandle_t g_xMutex;
SemaphoreHandle_t g_m_xMutex;
//事件组
EventGroupHandle_t g_xEventGroup;
EventGroupHandle_t g_max_xEventGroup;
EventGroupHandle_t g_mpu_xEventGroup;
EventGroupHandle_t g_blth_xEventGroup;
// 在全局定义队列
//QueueHandle_t xBluetoothQueue = NULL;
/* 全局数据结构定义 */
typedef struct {
    // 时间数据
    struct {
        uint8_t hours;
        uint8_t minutes;
        uint8_t seconds;
    } time;
    
    // 传感器数据
    struct {
        uint8_t heart_rate;   // 心率值
        uint8_t spo2;         // 血氧饱和度
        uint32_t steps;       // 步数计数
        float temperature;    // 体温
    } sensor;
    
    // 系统状态
    struct {
        bool display_on;      // 屏幕状态
        uint8_t battery;      // 电池电量
        bool ble_connected;   // 蓝牙连接状态
    } status;
}SystemData;


/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

#endif /* __MAIN_H */

