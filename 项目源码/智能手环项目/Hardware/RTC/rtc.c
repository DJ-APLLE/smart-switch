#include "rtc.h"
#include "usart.h"
#include <stdio.h>
#include "sys.h"
#include "lvgl_ui.h"
#include <string.h>

#define  BKP  0x0511

extern SystemContext g_ctx;

void Rtc_Init(void)
{
	
	RTC_InitTypeDef		RTC_InitStruct;
	RTC_TimeTypeDef		RTC_TimeStruct;
	RTC_DateTypeDef		RTC_DateStruct;
	//使能PWR时钟：
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
	//使能后备寄存器访问,它是断电可保存数据的寄存器 
	PWR_BackupAccessCmd(ENABLE);
	
	//判断后备寄存器值
	//RTC_BKP_DR0:这是一个寄存器
	if(RTC_ReadBackupRegister(RTC_BKP_DR0) != BKP) 
	{
	
		//配置RTC时钟源，使能RTC时钟：
		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
		RCC_RTCCLKCmd(ENABLE);
		//如果使用LSE，要打开LSE：
		RCC_LSEConfig(RCC_LSE_ON); //32.768kHz
		
		// 使用LSI（无需外部晶振）
//		RCC_LSICmd(ENABLE);  // 使能LSI //40kHz
//		while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET); // 等待LSI就绪
//		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);  // 选择LSI
//		RCC_RTCCLKCmd(ENABLE);
		
		//等待时钟源稳定
		//方法1
		//delay_ms(20);
		/* Wait till LSE is ready */  
		while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
		
		//32768Hz / (256 * 128) = 1Hz  每秒一个脉冲，方便转换为秒、分、时
		RTC_InitStruct.RTC_HourFormat	= RTC_HourFormat_24; //小时制选择
		RTC_InitStruct.RTC_AsynchPrediv	= 0x7F;		//异步预分频器 128分频  0-127
		RTC_InitStruct.RTC_SynchPrediv	= 0xFF;		//同步预分频器 256分频  0-32767
		//初始化RTC(同步/异步分频系数和时钟格式)：
		RTC_Init(&RTC_InitStruct);
		
		RTC_TimeStruct.RTC_H12		= RTC_H12_PM; //下午，在24小时制时，这个参数是无用
		RTC_TimeStruct.RTC_Hours	= HOURS; //时
		RTC_TimeStruct.RTC_Minutes	= MINUTES; //分
		RTC_TimeStruct.RTC_Seconds	= SECONDS; //秒
		//RTC_Format_BIN,写10进制，硬件自动转换为2进制进行存储
		RTC_SetTime (RTC_Format_BIN, &RTC_TimeStruct);
		
		
		RTC_DateStruct.RTC_Year		= YEAR; 	//年
		RTC_DateStruct.RTC_Month	= MONTH;	//月
		RTC_DateStruct.RTC_Date		= DATE;	//日
		RTC_DateStruct.RTC_WeekDay  = WEEKDAY;	//星期
		//设置日期：
		RTC_SetDate(RTC_Format_BIN, &RTC_DateStruct);
	
		//将BKP写入后备寄存器
		RTC_WriteBackupRegister(RTC_BKP_DR0, BKP);
	}
}


//typedef struct {
//  uint8_t RTC_WeekDay;  // 星期 (1-7)
//  uint8_t RTC_Month;    // 月 (1-12)
//  uint8_t RTC_Date;     // 日 (1-31)
//  uint8_t RTC_Year;     // 年 (0-99)
//} RTC_DateTypeDef;

//typedef struct {
//  uint8_t RTC_Hours;    // 小时 (0-23)
//  uint8_t RTC_Minutes;  // 分钟 (0-59)
//  uint8_t RTC_Seconds;  // 秒 (0-59)
//  uint8_t RTC_H12;      // 12小时制标志 (RTC_H12_AM/RTC_H12_PM)
//} RTC_TimeTypeDef;
const char* digit_to_chinese(int8_t digit) {
    // 定义数字到中文的映射表
    static const char* digit_map[] = {
        "零", "一", "二", "三", "四", "五", "六", "日"
    };

    // 检查输入范围
    if (digit >= 0 && digit <= 7) {
        return digit_map[digit];
    } else {
        return "无效数字"; // 或返回 NULL
    }
}

void Get_TIME(void)
{
	RTC_DateTypeDef get_Data = {0};
	RTC_TimeTypeDef get_Time = {0};
	RTC_GetDate(RTC_Format_BIN, &get_Data);	
	RTC_GetTime(RTC_Format_BIN, &get_Time);
	
	// 打印日期时间信息
//	printf("\r\n[RTC]当前日期: 20%d-%d-%d 星期%d\r\n", 
//           get_Data.RTC_Year, 
//           get_Data.RTC_Month, 
//           get_Data.RTC_Date, 
//           get_Data.RTC_WeekDay);
//    printf("[RTC]当前时间: %d:%d:%d\r\n", 
//           get_Time.RTC_Hours, 
//           get_Time.RTC_Minutes, 
//           get_Time.RTC_Seconds);
	
	g_ctx.year = get_Data.RTC_Year + 2000;
	g_ctx.month = get_Data.RTC_Month;
	g_ctx.day = get_Data.RTC_Date;
	g_ctx.weekend = get_Data.RTC_WeekDay;
//	memset((void *)g_ctx.weekend, 0, sizeof(g_ctx.weekend));
//	strncpy((char *)g_ctx.weekend, (const char *)digit_to_chinese(get_Data.RTC_WeekDay), strlen((const char *)digit_to_chinese(get_Data.RTC_WeekDay)));
	g_ctx.hour = get_Time.RTC_Hours;
	g_ctx.minute = get_Time.RTC_Minutes;
	g_ctx.second = get_Time.RTC_Seconds;
	
	// 打印日期时间信息
//	printf("\r\n[ctx]当前日期: %d-%d-%d 星期%d \r\n", 
//           g_ctx.year, 
//           g_ctx.month, 
//           g_ctx.day, 
//           g_ctx.weekend);
//    printf("[ctx]当前时间: %d:%d:%d\r\n", 
//           g_ctx.hour, 
//           g_ctx.minute, 
//           g_ctx.second);
}

// 重新设置时间
void Reset_Rtc_Init(uint8_t hours, uint8_t minutes, uint8_t seconds, uint8_t year, uint8_t month, uint8_t date, uint8_t weekend)
{
	
	RTC_InitTypeDef		RTC_InitStruct;
	RTC_TimeTypeDef		RTC_TimeStruct;
	RTC_DateTypeDef		RTC_DateStruct;
	//使能PWR时钟：
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
	//使能后备寄存器访问,它是断电可保存数据的寄存器 
	PWR_BackupAccessCmd(ENABLE);
	
	//配置RTC时钟源，使能RTC时钟：
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	RCC_RTCCLKCmd(ENABLE);
	//如果使用LSE，要打开LSE：
	RCC_LSEConfig(RCC_LSE_ON); //32.768kHz

	delay_ms(20);
	/* Wait till LSE is ready */  
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
	
	//32768Hz / (256 * 128) = 1Hz  每秒一个脉冲，方便转换为秒、分、时
	RTC_InitStruct.RTC_HourFormat	= RTC_HourFormat_24; //小时制选择
	RTC_InitStruct.RTC_AsynchPrediv	= 0x7F;		//异步预分频器 128分频  0-127
	RTC_InitStruct.RTC_SynchPrediv	= 0xFF;		//同步预分频器 256分频  0-32767
	//初始化RTC(同步/异步分频系数和时钟格式)：
	RTC_Init(&RTC_InitStruct);
	
	RTC_TimeStruct.RTC_H12		= RTC_H12_PM; //下午，在24小时制时，这个参数是无用
	RTC_TimeStruct.RTC_Hours	= hours; //时
	RTC_TimeStruct.RTC_Minutes	= minutes; //分
	RTC_TimeStruct.RTC_Seconds	= seconds; //秒
	
	
	
	RTC_DateStruct.RTC_Year		= year; 	//年
	RTC_DateStruct.RTC_Month	= month;	//月
	RTC_DateStruct.RTC_Date		= date;	//日
	RTC_DateStruct.RTC_WeekDay  = weekend;	//星期
	
	//RTC_Format_BIN,写10进制，硬件自动转换为2进制进行存储
	RTC_SetTime(RTC_Format_BIN, &RTC_TimeStruct);
	//设置日期：
	RTC_SetDate(RTC_Format_BIN, &RTC_DateStruct);
}

// 重新设置时间
void Reset_Time_Rtc_Init(uint8_t hours, uint8_t minutes, uint8_t seconds)
{
	
	RTC_InitTypeDef		RTC_InitStruct;
	RTC_TimeTypeDef		RTC_TimeStruct;
	RTC_DateTypeDef		RTC_DateStruct;
	//使能PWR时钟：
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
	//使能后备寄存器访问,它是断电可保存数据的寄存器 
	PWR_BackupAccessCmd(ENABLE);
	
	//配置RTC时钟源，使能RTC时钟：
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	RCC_RTCCLKCmd(ENABLE);
	//如果使用LSE，要打开LSE：
	RCC_LSEConfig(RCC_LSE_ON); //32.768kHz

	delay_ms(20);
	/* Wait till LSE is ready */  
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
	
	//32768Hz / (256 * 128) = 1Hz  每秒一个脉冲，方便转换为秒、分、时
	RTC_InitStruct.RTC_HourFormat	= RTC_HourFormat_24; //小时制选择
	RTC_InitStruct.RTC_AsynchPrediv	= 0x7F;		//异步预分频器 128分频  0-127
	RTC_InitStruct.RTC_SynchPrediv	= 0xFF;		//同步预分频器 256分频  0-32767
	//初始化RTC(同步/异步分频系数和时钟格式)：
	RTC_Init(&RTC_InitStruct);
	
	RTC_TimeStruct.RTC_H12		= RTC_H12_PM; //下午，在24小时制时，这个参数是无用
	RTC_TimeStruct.RTC_Hours	= hours; //时
	RTC_TimeStruct.RTC_Minutes	= minutes; //分
	RTC_TimeStruct.RTC_Seconds	= seconds; //秒
	//RTC_Format_BIN,写10进制，硬件自动转换为2进制进行存储
	RTC_SetTime (RTC_Format_BIN, &RTC_TimeStruct);
	
	//设置日期：
	RTC_SetDate(RTC_Format_BIN, &RTC_DateStruct);
}

//闹钟A初始化
void RTC_Alarm_AInit(void)
{
	
	RTC_AlarmTypeDef	RTC_AlarmStruct;
	RTC_TimeTypeDef 	RTC_AlarmTime;
	EXTI_InitTypeDef    EXTI_InitStructure;
	NVIC_InitTypeDef    NVIC_InitStructure;	
	
	//关闭闹钟：
	RTC_AlarmCmd(RTC_Alarm_A,DISABLE); 
	
	//闹钟时间设置
	RTC_AlarmTime.RTC_H12		= RTC_H12_AM; //上午，在24小时制时，这个参数是无用
	RTC_AlarmTime.RTC_Hours		= 21; //时
	RTC_AlarmTime.RTC_Minutes	= 23; //分
	RTC_AlarmTime.RTC_Seconds	= 10; //秒
	
	
	RTC_AlarmStruct.RTC_AlarmTime			= RTC_AlarmTime; //时间设置
	RTC_AlarmStruct.RTC_AlarmMask			= RTC_AlarmMask_None;//无掩码位，按实际设置时间来响应
	RTC_AlarmStruct.RTC_AlarmDateWeekDaySel	= RTC_AlarmDateWeekDaySel_Date; //按日期响应新课程 
	RTC_AlarmStruct.RTC_AlarmDateWeekDay	= 8;



	//配置闹钟参数：
	RTC_SetAlarm(RTC_Format_BIN,RTC_Alarm_A, &RTC_AlarmStruct);
	//开启配置闹钟中断：
	
	
	//配置外部中断控制器
	EXTI_InitStructure.EXTI_Line 	= EXTI_Line17;  			//外部中断线14
	EXTI_InitStructure.EXTI_Mode 	= EXTI_Mode_Interrupt; 	//中断模式
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising; //上升沿触发 
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;				//中断线使能
	EXTI_Init(&EXTI_InitStructure);
	
	//NVIC配置
	NVIC_InitStructure.NVIC_IRQChannel = RTC_Alarm_IRQn;   			//通道编号，可在stm32f4xx.h中查看
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01; 	//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;			//响应优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;					//通道使能
	NVIC_Init(&NVIC_InitStructure);
	
	//开启闹钟A中断
	RTC_ITConfig(RTC_IT_ALRA, ENABLE);
	//开启A闹钟：
	RTC_AlarmCmd(RTC_Alarm_A,ENABLE);

}



//闹钟B初始化
void RTC_Alarm_BInit(void)
{
	
	RTC_AlarmTypeDef	RTC_AlarmStruct;
	RTC_TimeTypeDef 	RTC_AlarmTime;
	EXTI_InitTypeDef    EXTI_InitStructure;
	NVIC_InitTypeDef    NVIC_InitStructure;	
	
	//关闭闹钟：
	RTC_AlarmCmd(RTC_Alarm_B,DISABLE); 
	
	//闹钟时间设置
	RTC_AlarmTime.RTC_H12		= RTC_H12_AM; //上午，在24小时制时，这个参数是无用
	RTC_AlarmTime.RTC_Hours		= 21; //时
	RTC_AlarmTime.RTC_Minutes	= 22; //分
	RTC_AlarmTime.RTC_Seconds	= 10; //秒
	
	
	RTC_AlarmStruct.RTC_AlarmTime			= RTC_AlarmTime; //时间设置
	RTC_AlarmStruct.RTC_AlarmMask			= RTC_AlarmMask_None;//
	RTC_AlarmStruct.RTC_AlarmDateWeekDaySel	= RTC_AlarmDateWeekDaySel_Date; //按日期响应新课程 
	RTC_AlarmStruct.RTC_AlarmDateWeekDay	= 8;


	//配置闹钟参数：
	RTC_SetAlarm(RTC_Format_BIN,RTC_Alarm_B, &RTC_AlarmStruct);
	//开启配置闹钟中断：
	
	
	//配置外部中断控制器
	EXTI_InitStructure.EXTI_Line 	= EXTI_Line17;  			//外部中断线14
	EXTI_InitStructure.EXTI_Mode 	= EXTI_Mode_Interrupt; 	//中断模式
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising; //上升沿触发 
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;				//中断线使能
	EXTI_Init(&EXTI_InitStructure);
	
	//NVIC配置
	NVIC_InitStructure.NVIC_IRQChannel = RTC_Alarm_IRQn;   			//通道编号，可在stm32f4xx.h中查看
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01; 	//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;			//响应优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;					//通道使能
	NVIC_Init(&NVIC_InitStructure);
	
	//开启闹钟B中断
	RTC_ITConfig(RTC_IT_ALRB, ENABLE);
	//开启B闹钟：
	RTC_AlarmCmd(RTC_Alarm_B,ENABLE);

}


//闹钟(包括闹钟A与闹钟B)中断服务代码
void RTC_Alarm_IRQHandler(void)
{
	//判断中断线状态，如果有中断，中断位标志为1
	if(EXTI_GetITStatus(EXTI_Line17) == SET)
	{
		//判断闹钟A的标志位是否置1
		if(RTC_GetFlagStatus(RTC_FLAG_ALRAF) == SET)
		{
			//亮灯
			PFout(9) = 0;
			//清空标志位
			RTC_ClearFlag(RTC_FLAG_ALRAF);
		}
		if(RTC_GetFlagStatus(RTC_FLAG_ALRBF) != RESET)
		{
			//亮灯
			PFout(10) = 0;
			//清空标志位
			RTC_ClearFlag(RTC_FLAG_ALRBF);
		}
		//清空中断线
		EXTI_ClearITPendingBit(EXTI_Line17);
	}
}


