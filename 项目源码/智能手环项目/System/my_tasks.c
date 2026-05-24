#include "my_tasks.h"
#include "FreeRTOS.h"
#include "task.h"
#include "usart.h"
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "my_tasks.h"
#include "semphr.h"
#include "dht11.h"
#include "bluetooth.h"
#include "tft.h"
#include "bmp.h"
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_demo_widgets.h"
#include "lvgl_ui.h"
#include "max30102.h"
#include "rtc.h"
#include "MPU6050.h"
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"
#include "event_groups.h"
#include "lvgl_ui.h"
#include "beep.h"


static TaskHandle_t lvgl_main_handle = NULL;
static TaskHandle_t blth_main_handle = NULL;
static TaskHandle_t max3_main_handle = NULL;
static TaskHandle_t rtc_main_handle = NULL;
static TaskHandle_t mpu_main_handle = NULL;
static TaskHandle_t sleep_main_handle = NULL;
static TaskHandle_t dht11_main_handle = NULL;
static TaskHandle_t dpsl_main_handle = NULL;

// 变量用于存储心率和血氧数据
u8 g_heart_rate = 0;
u8 g_spo2 = 0;

// 定义事件标志位（每个位代表一个事件）
#define HRSP_BIT    (1 << 0)  // 第0位：心率 血氧
#define STEP_BIT     (1 << 1)  // 第1位：计步
#define RTC_BIT         (1 << 2)  // 第2位：RTC
#define DHT11_BIT   (1 << 3)  // 第3位：DHT11
#define TASK_CLEAR_BIT          (0x00)   // 清空

// 任务优先级定义（数值越大优先级越高）
#define PRIORITY_UI           8  // LVGL图形界面，需要及时响应用户交互
#define PRIORITY_SLEEP        7  // 休眠检测，需要快速响应姿态变化
#define PRIORITY_MPU          5  // 运动检测和计步，实时性要求高
#define PRIORITY_MAX3         4  // 心率血氧检测，健康数据采集
#define PRIORITY_BT           9  // 蓝牙通信，有一定实时性要求
#define PRIORITY_DPSL         3  // 深度睡眠分析，可稍低优先级
#define PRIORITY_DHT11        2  // 温湿度检测，实时性要求不高
#define PRIORITY_RTC          1  // 时钟更新，周期较长，优先级最低

// 加速度阈值，用于检测步数
#define ACCEL_THRESHOLD 2000

// 上一次的加速度值
short last_ax = 0, last_ay = 0, last_az = 0;
uint32_t g_step_count = 0;
uint8_t g_font_step = 0;
uint8_t g_back_step = 0;

//存储温湿度信息
volatile uint8_t *g_dht11_data;


//休眠态
uint8_t g_sleep_status = 0;
uint8_t g_wake_status = 0;
// 创建事件组句柄
extern EventGroupHandle_t g_xEventGroup;
extern EventGroupHandle_t g_max_xEventGroup;//休眠和深度睡眠前置任务事件组句柄
extern EventGroupHandle_t g_mpu_xEventGroup;//休眠和深度睡眠前置任务事件组句柄
extern EventGroupHandle_t g_blth_xEventGroup;//蓝牙事件组句柄
/* 当前激活页面 */
extern volatile PageType current_page;

void Task_Init(void)
{
    // RTC任务默认开启，主界面要显示时间
    xEventGroupSetBits(g_xEventGroup, RTC_BIT);//RTC
    
    // 创建lvgl任务 - 高优先级，确保界面响应流畅
    xTaskCreate((TaskFunction_t )lvgl_main,  
              (const char*    )"lvgl_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 8,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_UI,  
              (TaskHandle_t*  )&lvgl_main_handle);
              
    // 创建sleep休眠任务 - 高优先级，快速响应休眠状态变化
    xTaskCreate((TaskFunction_t )sleep_main,  
              (const char*    )"sleep_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_SLEEP,  // 优先级调整为6
              (TaskHandle_t*  )&sleep_main_handle);
              
    // 创建mpu6050任务 - 高优先级，运动数据实时性要求高
    xTaskCreate((TaskFunction_t )mpu_main,  
              (const char*    )"mpu_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_MPU,  
              (TaskHandle_t*  )&mpu_main_handle); 
              
    // 创建blth任务 - 中高优先级，蓝牙通信有实时性要求
    xTaskCreate((TaskFunction_t )blth_main,  
              (const char*    )"blth_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 8,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_BT,  
              (TaskHandle_t*  )&blth_main_handle);

    // 创建dpsl任务 - 中优先级，深度睡眠分析
    xTaskCreate((TaskFunction_t )dpsl_main,  
              (const char*    )"dpsl_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_DPSL,  
              (TaskHandle_t*  )&dpsl_main_handle);
              
    // 创建max30102任务 - 高优先级，健康数据采集
    xTaskCreate((TaskFunction_t )max3_main,  
              (const char*    )"max3_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_MAX3,  
              (TaskHandle_t*  )&max3_main_handle); 
              
    // 创建dht11任务 - 中优先级，温湿度检测
    xTaskCreate((TaskFunction_t )dht11_main,  
              (const char*    )"dht11_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_DHT11,  
              (TaskHandle_t*  )&dht11_main_handle);
              
    // 创建rtc时间任务 - 低优先级，时钟更新周期长
    xTaskCreate((TaskFunction_t )rtc_main,  
              (const char*    )"rtc_main",
              (uint16_t       )configMINIMAL_STACK_SIZE * 4,  
              (void*          )NULL,
              (UBaseType_t    )PRIORITY_RTC,  
              (TaskHandle_t*  )&rtc_main_handle); 
}



static void lvgl_main(void* pvParameters)
{
	
	// 初始化
	lv_init();
	//初始化lvgl显示设备
	lv_port_disp_init();
	// 初始化lvgl输入设备
    lv_port_indev_init();
	init_all_screens(); // 初始化所有屏幕
	
//	create_time_ui();
	//lv_demo_widgets();
	
	printf("[1]lvgl任务成功\r\n");
    while(1) {
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            // 临界区开始
		
			lv_task_handler();//lvgl资源刷新
			
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
//        } else {
//            printf("lvgl任务: 获取锁超时\n");
        }
        vTaskDelay(pdMS_TO_TICKS(5)); // 5ms延迟
    }
} 

static void blth_main(void* pvParameters)
{
	

	Usart3_Init(9600);//蓝牙初始化
	ble_set_config();//蓝牙设置
	Time2_Init();//蓝牙定时器
	
	printf("[2]blth任务成功\r\n");
    while(1) {
//		xEventGroupWaitBits(g_blth_xEventGroup, 0x01 , pdTRUE, pdTRUE, portMAX_DELAY);
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
			
			JG_BT_Cmd();
			
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // 5ms延迟
    }
} 


static void max3_main(void* pvParameters)
{
	
	// 初始化MAX30102
    max30102_init();
	// 设置数据缓冲区
    MAX30102_data_set();
	printf("[3]max30102任务成功\r\n");
	xEventGroupSetBits(g_max_xEventGroup, 0x01);
    while(1) {
//		xEventGroupWaitBits(g_xEventGroup, HRSP_BIT , pdFALSE, pdTRUE, portMAX_DELAY);
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
            
			 // 直接获取心率和血氧数据
			MAX30102_get(&g_heart_rate, &g_spo2);
			// 打印结果
//			if(g_heart_rate > 0 && g_spo2> 0)
//				printf("Heart Rate: %d bpm, SpO2: %d%%\r\n", g_heart_rate, g_spo2);
			// 在MAX30102任务中直接调用
			update_heart_rate_display(g_heart_rate); 
			update_spo2_display(g_spo2);
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
//        } else {
//            printf("max30102任务: 获取锁超时\n");
        }
        vTaskDelay(pdMS_TO_TICKS(500));// 延时一段时间
    }
} 

// 温湿度任务
static void dht11_main(void* pvParameters)
{
	
	//初始化温湿度传感器
	Dht11_Init();
	BEEP_Init();//蜂鸣器初始化
	printf("[4]温湿度任务成功\r\n");
    while(1) {
//		xEventGroupWaitBits(g_xEventGroup, DHT11_BIT , pdFALSE, pdTRUE, portMAX_DELAY);
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
            
			g_dht11_data = Get_DHT11_Data(); //获取数据
			
			update_environment_display(g_dht11_data);//更新显示数据
			
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
//        } else {
//            printf("max30102任务: 获取锁超时\n");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));// 延时一段时间
    }
} 


static void rtc_main(void* pvParameters)
{
	
	// 初始化RTC
	Rtc_Init();
	printf("[5]rtc时间任务成功\r\n");
    while(1) {
//		xEventGroupWaitBits(g_xEventGroup, RTC_BIT , pdFALSE, pdTRUE, portMAX_DELAY);
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
			
						
            Get_TIME();
			
			update_time_display();
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
//        } else {
//            printf("max30102任务: 获取锁超时\n");
        }
        vTaskDelay(pdMS_TO_TICKS(500));// 延时一段时间
    }
} 


static void dpsl_main(void* pvParameters)
{
	
	xEventGroupWaitBits(g_max_xEventGroup, 0x01 , pdTRUE, pdTRUE, portMAX_DELAY);
	
	uint8_t last_hr, last_sp;
	
	printf("[6]深度睡眠检测dpsl任务成功\r\n");
	
    while(1) {
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始			
			last_hr = g_heart_rate;
			last_sp = g_spo2;
			
			
			if(g_heart_rate == last_hr && g_spo2 == last_sp && 
				g_heart_rate <= 80 && g_spo2 >= 95) //只有心率和血氧平稳才算一秒
			{
				g_sleep_data.deep_sleep_duration++;
			}
						
			update_sleep_display(g_heart_rate, g_spo2);
			
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);
//        } else {
//            printf("max30102任务: 获取锁超时\n");
        }
        vTaskDelay(pdMS_TO_TICKS(950));// 延时一段时间
    }
} 



// 步数检测函数
void step_detection(short ax, short ay, short az, float pitch, float roll, float yaw) {
    // 计算加速度的变化
    short delta_ax = abs(ax - last_ax);
    short delta_ay = abs(ay - last_ay);
    short delta_az = abs(az - last_az);
	
    // 判断是否超过阈值//判断速度是否够
    if (delta_ax > ACCEL_THRESHOLD || delta_ay > ACCEL_THRESHOLD || delta_az > ACCEL_THRESHOLD) {
		
		if(pitch >= 30 && g_font_step == 0)//判断位置是否够
		{
			// 前摆臂
			// 步数加1
			g_step_count++;
			g_font_step = 1;
			g_back_step = 0;
		}
		else if(pitch <= -30 && g_back_step == 0)//判断位置是否够
		{
			// 后摆臂
			// 步数加1
			g_step_count++;
			g_back_step = 1;
			g_font_step = 0;
			
		}
    }

    // 更新上一次的加速度值
    last_ax = ax;
    last_ay = ay;
    last_az = az;
}

static void mpu_main(void* pvParameters)
{
	
	printf("[7]mpu任务成功\r\n");
	uint8_t res1, res2;
	short ax, ay, az;
	float pitch,roll,yaw; 		//欧拉角pitch 俯仰角(对应点头) roll横滚角(对应左右倾斜) yaw偏航角(对应左右转)
	//初始化MPU6050	

	MPU_Init();
	

	while(mpu_dmp_init())
	{
		printf("MPU6050 ERROR \r\n");
		delay_ms(500);
	}
	
	
	xEventGroupSetBits(g_mpu_xEventGroup, 0x01);
    while(1) {
//		xEventGroupWaitBits(g_xEventGroup, STEP_BIT , pdFALSE, pdTRUE, portMAX_DELAY);
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
			
			res2 = mpu_dmp_get_data(&pitch, &roll, &yaw);
			if (res2 == 0) {
				// 获取加速度数据
				res1 = MPU_Get_Accelerometer(&ax, &ay, &az);
				
				if(res1 == 0)
				{
					// 进行步数检测
					step_detection(ax, ay, az, pitch, roll, yaw);
					g_step_data.steps = g_step_count;
					update_step_display();
					// 打印步数
					//printf("Step count: %d\r\n", g_step_count);
				}
				
				
			}
            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);

        }
        vTaskDelay(pdMS_TO_TICKS(200));// 延时一段时间
    }
} 

/* Tick 钩子函数实现 */
void vApplicationTickHook(void) {
    lv_tick_inc(1); // 每 Tick 增加 1ms
}

/* 进入低功耗前所需要执行的操作 */
void PRE_SLEEP_PROCESSING(void)
{
 /* 关闭部分外设时钟，仅作演示 */
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, DISABLE);//USB串口
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, DISABLE);//保留mpu6050和max30102
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, DISABLE);//IIC
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, DISABLE);//IIC
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, DISABLE);//touch
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, DISABLE);//LED
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, DISABLE);//LED BEEP
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, DISABLE);//tft dht11
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, DISABLE);//tft
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, DISABLE);//蓝牙串口
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, DISABLE);//USB串口
}
/* 退出低功耗后所需要执行的操作 */
void POST_SLEEP_PROCESSING(void)
{
 /* 重新打开部分外设时钟，仅作演示 */
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);//USB串口
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);//保留mpu6050和max30102
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);//IIC
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);//IIC
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);//touch
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);//LED
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);//LED BEEP
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);//tft dht11
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);//tft
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);//蓝牙串口
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);//USB串口
	
	
}



static void jg_sleep(float pitch, float roll, float yaw)
{
	//唤醒
	if((pitch >= -10 && pitch <= 10) && 
		(roll >= -10 && roll <= 10) && 
		(yaw >= -10 && yaw <= 10))
	{
//		printf("未休眠 \r\n");
		// 加载默认屏幕（主页面）
		if(g_sleep_status == 0)
		{	
			
			POST_SLEEP_PROCESSING();
			load_screen(PAGE_MAIN, LV_SCR_LOAD_ANIM_NONE);
			g_sleep_status = 1;
			g_wake_status = 0;
		}
	}else{
		
//		printf("休眠 \r\n");
		
		// 加载休眠页面
		if(g_wake_status == 0 && current_page == PAGE_MAIN)
		{
			
			load_screen(PAGE_SLEEP_MODE, LV_SCR_LOAD_ANIM_NONE);
			g_wake_status = 1;
			g_sleep_status = 0;
			PRE_SLEEP_PROCESSING();
			
		}
	}
}

static void sleep_main(void* pvParameters)
{
	xEventGroupWaitBits(g_mpu_xEventGroup, 0x01 , pdTRUE, pdTRUE, portMAX_DELAY);
	
	float pitch,roll,yaw; 		//欧拉角pitch 俯仰角(对应点头) roll横滚角(对应左右倾斜) yaw偏航角(对应左右转)
	short ax, ay, az;
	uint8_t res;
	printf("[8]sleep任务成功\r\n");
    while(1) {
		// 获取互斥锁（等待最多100ms）
        if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            // 临界区开始
			
			res = mpu_dmp_get_data(&pitch, &roll, &yaw);
			if (res == 0) {
				
				// 进行休眠检测
				jg_sleep(pitch, roll, yaw);
			}

            // 临界区结束
            
            // 释放互斥锁
            xSemaphoreGive(g_xMutex);

        }
        vTaskDelay(pdMS_TO_TICKS(200)); 
    }
} 

