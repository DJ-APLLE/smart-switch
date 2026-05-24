#ifndef __MY_TASKS_H
#define __MY_TASKS_H

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "my_tasks.h"
#include "semphr.h"


#define SLIDE_THRESHOLD 50  // 滑动触发阈值（像素）
#define MIN_SLIDE_DISTANCE 20  // 最小滑动距离（像素）
#define MAX_SLIDE_TIME 500    // 最大滑动时间（ms）

// 滑屏方向
typedef enum {
    SLIDE_NONE = 0,
    SLIDE_UP,
    SLIDE_DOWN,
    SLIDE_LEFT,
    SLIDE_RIGHT
} SlideDirection;

static void lvgl_main(void* pvParameters);
static void blth_main(void* pvParameters);
static void max3_main(void* pvParameters);
static void rtc_main(void* pvParameters);
static void mpu_main(void* pvParameters);
static void sleep_main(void* pvParameters);
static void dpsl_main(void* pvParameters);
static void max3_main(void* pvParameters);
static void dht11_main(void* pvParameters);

void Task_Init(void);

//声明互斥锁句柄
extern SemaphoreHandle_t g_xMutex;
extern SemaphoreHandle_t g_m_xMutex;

#endif

