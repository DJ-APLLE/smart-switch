#include "bluetooth.h"
#include <string.h>
#include <stdio.h>
#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"
#include "my_tasks.h"
#include "rtc.h"
#include "lvgl_ui.h"
#include "event_groups.h"
#include "queue.h"

volatile u8 g_buf_count = 0;
volatile u8 g_bt_buffer[64] = {0};
volatile u8 g_flag = 0;
volatile u8 g_auto_get_DH_flag = 0;
volatile u8 g_is_send_flag = 0;
volatile u8 g_TIM2_count = 0, g_finish_count = 1;
extern volatile uint8_t *g_dht11_data;
extern StepData g_step_data;       // 计步数据
extern EventGroupHandle_t g_blth_xEventGroup;//蓝牙事件组句柄
/**************************
蓝牙名称：PLL.CHEN
蓝牙命令：
获取温湿度：
HCB[模式][状态]
模式 ： 1获取数据  2自动获取  3修改自动获取时间
状态 ： 0无        1启动      1~8(间隔时间)
        1获取      0关闭      

设置时间：
HCT00(小时)00（分钟）00（秒钟）00（年）00（月）00(日) 0（星期）:

获取步数：
HCS1：
**************************/

/******************************
PB10 PB11

*******************************/
void Usart3_Init(uint32_t myBaudRate)
{
	
	GPIO_InitTypeDef 	GPIO_InitStructure;
	USART_InitTypeDef	USART_InitStruct;
	NVIC_InitTypeDef    NVIC_InitStructure;
	
	//串口时钟使能，GPIOA时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

	//GPIO 初始化设置：要设置模式为复用功能。
	GPIO_InitStructure.GPIO_Pin 	= GPIO_Pin_11|GPIO_Pin_10;	
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_AF;	//复用功能
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_50MHz; //输出速率
	GPIO_InitStructure.GPIO_OType 	= GPIO_OType_PP; //推挽输出
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP ; //上拉
	GPIO_Init(GPIOB, &GPIO_InitStructure); 		
	
	
	//设置引脚复用器映射：调用 GPIO_PinAFConfig 函数。
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource11, GPIO_AF_USART3);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_USART3);
	

	
	USART_InitStruct.USART_BaudRate		= myBaudRate;  //波特率
	USART_InitStruct.USART_Mode			= USART_Mode_Tx|USART_Mode_Rx; //设置可收可发--全双工
	USART_InitStruct.USART_Parity		= USART_Parity_No; //无奇偶校验	
	USART_InitStruct.USART_StopBits		= USART_StopBits_1; //1位停止位
	USART_InitStruct.USART_WordLength	= USART_WordLength_8b; //字长：1字节
	USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None; //无硬件控制流
	//5、串口参数初始化：设置波特率，字长，奇偶校验等参数。
	USART_Init(USART3, &USART_InitStruct);
	
	
	//希望有数据到来，产生中断，去取数据
	//开启中断并且初始化 NVIC，使能中断（如果需要开启串口中断才需要这个步骤）
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;   				//通道编号，可在stm32f4xx.h中查看
	//提高优先级
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00; 	//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;			//响应优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;					//通道使能
	NVIC_Init(&NVIC_InitStructure);	
	
	
	//配置为接收中断（表示有数据过来，CPU要中断进行接收）
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE); 

	//使能串口。
	USART_Cmd(USART3, ENABLE);

}

void USART3_IRQHandler(void)
{
	u8 rx_data;
	//判断串口接收标志位的标志位
	if(USART_GetITStatus(USART3, USART_IT_RXNE) == SET)
	{
		//清空标志位，方便接收一位数据
		USART_ClearITPendingBit(USART3, USART_IT_RXNE);
		//接受数据
		rx_data = USART_ReceiveData(USART3);
		printf("收到%c\r\n", rx_data);
		if(g_buf_count < sizeof(g_bt_buffer) - 1)
		{
			g_bt_buffer[g_buf_count++] = rx_data;
			if(rx_data == ':') 
			{
				g_bt_buffer[g_buf_count] = '\0';
				g_flag = 1;
//				xEventGroupSetBits(g_blth_xEventGroup, 0x01);
			}
//			printf("[cmd]:[%s]\r\n",g_bt_buffer);
		}
		else
		{
			g_buf_count = 0;
			memset(g_bt_buffer, 0, 64);   // 清空缓冲区
		}
		if(g_bt_buffer[0] != 'H')
		{
			g_buf_count = 0;
			memset(g_bt_buffer, 0, 64);   // 清空缓冲区
		}
		//将收到的数据发送出去
		//USART_SendData(USART3, rx_data);
	}
		
}	




void Time2_Init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	// 使能TIM2时钟 APB1总线
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	
	// 配置TIM2时钟属性
	TIM_TimeBaseStructure.TIM_Period		=	1000000 - 1; 	//APB1 84MHz  最大2^32 = 4,294,967,296;
	TIM_TimeBaseStructure.TIM_Prescaler		=	84 - 1;     //  1000000/1000000 = 1s
	TIM_TimeBaseStructure.TIM_CounterMode	= 	TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_ClockDivision	=	0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	
	// 配置TIM2中断属性
	NVIC_InitStructure.NVIC_IRQChannel						=	TIM2_IRQn;	// TIM2中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority	=	0x01;		//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority			=	0x01;		//子优先级 （响应优先级）
	NVIC_InitStructure.NVIC_IRQChannelCmd					=	ENABLE;		//使能中断
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);								//使能TIM2更新中断
	
	TIM_Cmd(TIM2, ENABLE);	
}

void TIM2_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)	// 检查中断标志
	{
		// 中断任务
		if(g_TIM2_count == g_finish_count)
		{
			if(g_auto_get_DH_flag == 1)
			{
				g_is_send_flag = 1;
			}
			g_TIM2_count = 0;
		}
		g_TIM2_count++;
		
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);// 清除中断标志
	}
}

void usart3_send_str(const char *pbuf)
{
	const char *p = pbuf;
    
       //检测当前p的指针有效性
     //*p检测是否为非0  
     while(p && *p)
     {
        USART_SendData(USART3,*p++);
        while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)==RESET);// 等待发送缓冲区空
     }
	 while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET);      // 等待TC
}
//蓝牙模块设置
void ble_set_config(void)
{
	delay_s(1);
	usart3_send_str("ATE0\r\n");  // 关闭回显
	delay_s(1);
	//设置好模块的名字
	usart3_send_str("AT+NAMEPLL.CHEN\r\n");
	delay_s(1);

	//重新启动模块
	usart3_send_str("AT+RESET\r\n");
	delay_s(2);
}
//发送信息到手机
void Send_TH_Data_To_Ph(void)
{
	char data[128];
	static u8 local_data[4]; // 局部存储数据副本
    memcpy(local_data, (u8*)g_dht11_data, 4); // 复制数据避免被修改
	
    snprintf(data, sizeof(data), "[Temperature]:%d.%dC[Humidity]:%d.%d%%", 
             local_data[2], local_data[3], local_data[0], local_data[1]);
	data[strlen(data)] = '\0';
    usart3_send_str(data);
	//delay_ms(10);
	//printf("%s\r\n",data);
}
//蓝牙命令控制
void BT_Control(volatile u8* cmd)
{
	printf("获取命令:[%s] \r\n", cmd);
	// 获取温湿度
    // 检查命令格式是否正确：HCB[模式][状态]:
    if(cmd[0] == 'H' && cmd[1] == 'C' && cmd[2] == 'B' && 
       (cmd[3] >= '1' && cmd[3] <= '3') && 
       (cmd[4] >= '0' && cmd[4] <= '8') && 
       cmd[5] == ':')
    {
        u8 led_num = cmd[3] - '0'; // 蓝牙模式 1获取数据 2自动获取 3修改自动获取时间
        u8 state = cmd[4] - '0';   // 状态     0不启动   1启动     1~8(间隔时间)
        
        switch(led_num)
        {
            case 1:
                Send_TH_Data_To_Ph(); 
                break;
            case 2:
                g_auto_get_DH_flag = (state != 0) ? 1 : 0;
                break;
			case 3:
				if(state == 0)
					break;
                g_finish_count = state;
				g_TIM2_count = 0;
                break;
            default:
                break;
        }
		//printf("温湿度命令成功\r\n");
		return;
    }
	
	//设置时间：命令HCT00(小时)00（分钟）00（秒钟）00（年）00（月）00(日) 0（星期）:
	if (cmd[0] == 'H' && cmd[1] == 'C' && cmd[2] == 'T' &&
		// 检查小时 (00-23)
		((cmd[3] >= '0' && cmd[3] <= '1') || (cmd[3] == '2' && cmd[4] >= '0' && cmd[4] <= '3')) &&
		// 检查分钟 (00-59)
		(cmd[5] >= '0' && cmd[5] <= '5') && (cmd[6] >= '0' && cmd[6] <= '9') &&
		// 检查秒钟 (00-59)
		(cmd[7] >= '0' && cmd[7] <= '5') && (cmd[8] >= '0' && cmd[8] <= '9') &&
		// 检查年份 (00-99)
		(cmd[9] >= '0' && cmd[9] <= '9') && (cmd[10] >= '0' && cmd[10] <= '9') &&
		// 检查月份 (01-12)
		((cmd[11] == '0' && cmd[12] >= '1' && cmd[12] <= '9') || 
		 (cmd[11] == '1' && (cmd[12] == '0' || cmd[12] == '1' || cmd[12] == '2'))) &&
		// 检查日期 (01-31)
		((cmd[13] == '0' && cmd[14] >= '1' && cmd[14] <= '9') || 
		 (cmd[13] == '1' || cmd[13] == '2') && (cmd[14] >= '0' && cmd[14] <= '9') || 
		 (cmd[13] == '3' && (cmd[14] == '0' || cmd[14] == '1'))) &&
		// 检查星期 (1-7)
		(cmd[15] >= '1' && cmd[15] <= '7') &&
		cmd[16] == ':') // 确保命令字符串结束
	{
		// 命令格式正确，处理时间设置
		uint8_t hour = (cmd[3] - '0') * 10 + (cmd[4] - '0');
		uint8_t minute = (cmd[5] - '0') * 10 + (cmd[6] - '0');
		uint8_t second = (cmd[7] - '0') * 10 + (cmd[8] - '0');
		uint8_t year = (cmd[9] - '0') * 10 + (cmd[10] - '0');
		uint8_t month = (cmd[11] - '0') * 10 + (cmd[12] - '0');
		uint8_t day = (cmd[13] - '0') * 10 + (cmd[14] - '0');
		uint8_t weekday = cmd[15] - '0';
		// 蓝牙设置RTC重置时间
		Reset_Rtc_Init(hour, minute, second, year, month, day, weekday);
		//printf("重设时间成功\r\n");
		return;
	}
	
	//获取步数 命令HCS1：
	if(cmd[0] == 'H' && cmd[1] == 'C' && cmd[2] == 'S' && cmd[3] == '1' && cmd[4] == ':')
	{
		char buf[128];
		static uint32_t local_steps;//临时存数据
		local_steps = g_step_data.steps;
		snprintf(buf, sizeof(buf),"step:%d", local_steps);
		buf[strlen(buf)] = '\0';
		usart3_send_str(buf);
		//printf("获取步数成功\r\n");
		//delay_ms(10);
		return;
	}
	
	printf("错误命令\r\n");
}
void clear_buf(volatile u8* cmd)
{
	int i;
	for(i=0;i<32;i++)
	{
		g_bt_buffer[i] = 0;
	}
}
//判断蓝牙命令
void JG_BT_Cmd(void)
{
	//printf("进行蓝牙命令判断 \r\n");
	if(g_flag == 1)
	{
		//portENTER_CRITICAL();  // 保护命令处理过程
        BT_Control(g_bt_buffer);
        memset(g_bt_buffer, 0, sizeof(g_bt_buffer));
        g_flag = 0;
        g_buf_count = 0;
//		printf("g_buf_count:[%d] g_bt_buffer:[%s]\r\n", g_buf_count, g_bt_buffer);
        //portEXIT_CRITICAL();
	}
	//判断自动发送
	if(g_is_send_flag == 1)
	{
		Send_TH_Data_To_Ph(); 
		g_is_send_flag = 0;
	}
}



