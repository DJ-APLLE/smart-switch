#include "main.h"
//#include "includes.h"
#include "tim.h"

SystemData g_sys_data;

int main(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); //抢占优先级分组3：8个抢占优先级级别，每个级别内有2个子优先级
	g_xMutex = xSemaphoreCreateMutex(); //UI相关互斥锁
	g_m_xMutex = xSemaphoreCreateMutex(); //非UI互斥锁
	g_xEventGroup = xEventGroupCreate(); //事件组
	g_max_xEventGroup = xEventGroupCreate(); //休眠和深度睡眠前置任务事件组
	g_mpu_xEventGroup = xEventGroupCreate(); //休眠和深度睡眠前置任务事件组
	g_blth_xEventGroup = xEventGroupCreate();//蓝牙事件组
//	xBluetoothQueue = xQueueCreate(32, sizeof(uint8_t));//队列
	Led_Init();//LED初始化
	Usart1_Init(115200);//串口1初始化
	//Dht11_Init();//dht11初始化
	//BEEP_Init();//蜂鸣器初始化
	//lcd_init();//lcd初始化
	//lcd_clear(WHITE);//清屏（白屏）
	//lcd_set_direction(0);//设置屏幕方向
	//tp_init();//屏幕硬件初始化并输出设备信息
	Task_Init();//任务初始化
	
	printf("启动前堆内存: %d\r\n", xPortGetFreeHeapSize());
	
	/* 开启任务调度 */
	vTaskStartScheduler(); 
	
	
	while(1)
	{
		
	}
	
}


