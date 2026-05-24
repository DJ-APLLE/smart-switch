#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"

void delay_us(uint32_t nus)
{		
	uint32_t ticks;
	uint32_t told,tnow,tcnt=0;
	uint32_t reload=SysTick->LOAD;	//系统定时器的重载值	    	 
	ticks=nus*(SystemCoreClock/1000000);//需要的节拍数 
	told=SysTick->VAL;        	//刚进入时的计数器值
 
	/* 挂起调度器[可选,会导致高优先级任务无法抢占当前任务，但能够提高当前任务时间的精确性] */
	vTaskSuspendAll();	
 
	while(1)
	{
		tnow=SysTick->VAL;
		
		if(tnow!=told)
		{	 
			/* SYSTICK是一个递减的计数器 */
			if(tnow<told)
				tcnt+=told-tnow;		
			else 
				tcnt+=reload-tnow+told+1;	  
			
			told=tnow;
			
			/* 时间超过/等于要延迟的时间,则退出。*/
			if(tcnt>=ticks)
				break;			
		}  
	}

	/* 恢复调度器[可选] */
	xTaskResumeAll();
}  

void delay_ms(uint32_t nms)
{
	vTaskDelay(nms);
}

void delay_s(uint32_t ns)
{
	vTaskDelay(ns * 1000);
}

//粗延时，用于初始化
void delay_init_us(uint32_t us) 
{
    volatile uint32_t i, j;
    for (i = 0; i < us; i++) {
        for (j = 0; j < SystemCoreClock / 1000000 / 4; j++);  // 根据主频调整
    }
}

void delay_init_ms(uint32_t ms) 
{
    while (ms--) {
        delay_init_us(1000);
    }
}

