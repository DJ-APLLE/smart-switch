#include "beep.h"
#include "delay.h"

/*
PF8
*/
void BEEP_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_25MHz;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOF, &GPIO_InitStruct);
}


void BEEP_ON(void)
{
	GPIO_SetBits(GPIOF, GPIO_Pin_8);
}

void BEEP_OFF(void)
{
	GPIO_ResetBits(GPIOF, GPIO_Pin_8);
}


