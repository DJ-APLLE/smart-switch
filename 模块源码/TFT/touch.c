//#include "includes.h"
#include "touch.h"

/* 全局变量定义区 */
static NVIC_InitTypeDef NVIC_InitStructure;    // NVIC中断配置结构体
static EXTI_InitTypeDef EXTI_InitStructure;     // 外部中断配置结构体
static GPIO_InitTypeDef GPIO_InitStructure;     // GPIO配置结构体

volatile uint32_t g_tp_event = 0;               // 触摸事件标志(原子操作)
uint16_t g_tp_x, g_tp_y;                       // 触摸坐标缓存
uint8_t g_tp_finger_num = 0;                   // 触摸点数统计

/**
  * @brief  配置触摸屏SDA引脚工作模式
  * @param  pin_mode: 引脚模式(GPIO_Mode_IN/GPIO_Mode_OUT)
  * @note   支持两种硬件引脚定义方案
  */
void tp_sda_pin_mode(GPIOMode_TypeDef pin_mode)
{
#if TP_PIN_DEF == TP_PIN_DEF_1    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;     // 使用PD14引脚
    GPIO_InitStructure.GPIO_Mode = pin_mode;       // 设置输入/输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD; // 开漏输出模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 高速模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;  // 无上拉
    GPIO_Init(GPIOD, &GPIO_InitStructure);    
#endif 
    
#if TP_PIN_DEF == TP_PIN_DEF_2   
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;      // 使用PD7引脚
	GPIO_InitStructure.GPIO_Mode = pin_mode;	//设置输出/输入模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;	//开漏模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;//设置IO的速度为100MHz，频率越高性能越好，频率越低，功耗越低
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;//不需要上拉电阻
    GPIO_Init(GPIOD, &GPIO_InitStructure);    
#endif
}

/**
  * @brief  I2C起始信号
  * @note   产生标准的I2C起始条件
  */
void tp_i2c_start(void)
{
    tp_sda_pin_mode(GPIO_Mode_OUT);  // 确保SDA为输出
    
    /* 标准I2C起始时序 */
    TP_SCL_W = 1;
    TP_SDA_W = 1;
    delay_init_us(1);
    
    TP_SDA_W = 0;
    delay_init_us(1);

    TP_SCL_W = 0;
    delay_init_us(1);
}

/**
  * @brief  I2C停止信号
  * @note   产生标准的I2C停止条件
  */
void tp_i2c_stop(void)
{
    tp_sda_pin_mode(GPIO_Mode_OUT);  // 确保SDA为输出
    
    /* 标准I2C停止时序 */
    TP_SCL_W = 1;
    TP_SDA_W = 0;
    delay_init_us(1);
    
    TP_SDA_W = 1;
    delay_init_us(1);
}

/**
  * @brief  I2C发送单字节数据
  * @param  byte: 待发送的数据字节
  */
void tp_i2c_send_byte(uint8_t byte)
{
    int32_t i;
    tp_sda_pin_mode(GPIO_Mode_OUT);  // 确保SDA为输出
    
    /* 字节传输起始条件 */
    TP_SCL_W = 0;
    TP_SDA_W = 0;
    delay_init_us(1);
    
    /* 逐位传输(MSB First) */
    for(i = 7; i >= 0; i--) {
        if(byte & (1 << i))
            TP_SDA_W = 1;
        else
            TP_SDA_W = 0;
    
        delay_init_us(1);
    
        /* 时钟上升沿锁存数据 */
        TP_SCL_W = 1;
        delay_init_us(1);
        
        TP_SCL_W = 0;
        delay_init_us(1);        
    }
}

/**
  * @brief  I2C发送应答信号
  * @param  ack: 应答类型(0:ACK, 1:NACK)
  */
void tp_i2c_ack(uint8_t ack)
{
    tp_sda_pin_mode(GPIO_Mode_OUT);  // 确保SDA为输出
    
    /* 应答时序 */
    TP_SCL_W = 0;
    TP_SDA_W = 0;
    delay_init_us(1);
    
    ack ? (TP_SDA_W = 1) : (TP_SDA_W = 0);

    delay_init_us(1);

    /* 时钟上升沿锁存应答 */
    TP_SCL_W = 1;
    delay_init_us(1);
    
    TP_SCL_W = 0;
    delay_init_us(1);        
}

/**
  * @brief  I2C等待应答信号
  * @return 应答状态(0:ACK, 1:NACK)
  */
uint8_t tp_i2c_wait_ack(void)
{
    uint8_t ack;
    tp_sda_pin_mode(GPIO_Mode_IN);  // 切换SDA为输入
    
    /* 第9个时钟周期检测应答 */
    TP_SCL_W = 1;
    delay_init_us(1);
    
    ack = TP_SDA_R ? 1 : 0;
    
    /* 保持总线控制权 */
    TP_SCL_W = 0;
    delay_init_us(1);

    return ack;
}

/**
  * @brief  I2C接收单字节数据
  * @return 接收到的数据字节
  */
uint8_t tp_i2c_recv_byte(void)
{
    uint8_t d = 0;
    int32_t i;
    
    tp_sda_pin_mode(GPIO_Mode_IN);  // 确保SDA为输入
    
    /* 逐位接收(MSB First) */
    for(i = 7; i >= 0; i--) {
        TP_SCL_W = 1;
        delay_init_us(1);
        
        if(TP_SDA_R)
            d |= 1 << i;
        
        TP_SCL_W = 0;
        delay_init_us(1);    
    }

    return d;
}

/**
  * @brief  触摸屏底层硬件初始化
  * @note   根据不同的硬件定义配置GPIO和中断
  */
void tp_lowlevel_init(void)
{
#if TP_PIN_DEF == TP_PIN_DEF_1    
    /* 硬件方案1初始化 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD | RCC_AHB1Periph_GPIOF, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    /* I2C引脚配置 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_4 | GPIO_Pin_14;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 默认电平状态 */
    TP_SCL_W = 1;
    TP_SDA_W = 1;    
    
    /* 中断引脚配置 */
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_Init(GPIOF, &GPIO_InitStructure);
    
    /* 外部中断12配置 */
    EXTI_InitStructure.EXTI_Line = EXTI_Line12;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
    
    /* NVIC中断配置 */
    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x06;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);    
    
    TP_RST = 1;  // 释放复位
#endif

#if TP_PIN_DEF == TP_PIN_DEF_2
    /* 硬件方案2初始化 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    /* I2C引脚配置 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;				//设置输出模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;				//开漏模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;			//设置IO的速度为100MHz，频率越高性能越好，频率越低，功耗越低
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;			//不需要上拉电阻
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 默认电平状态 */
    TP_SCL_W = 1;
    TP_SDA_W = 1;    

    /* 复位引脚配置 */
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    /* 中断引脚配置 */
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    /* 外部中断映射 */
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOC, EXTI_PinSource8);
    
    /* 配置外部中断8相关的参数 */
	EXTI_InitStructure.EXTI_Line = EXTI_Line8;	//外部中断8
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;//中断
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;  //检测按键的按下，使用下降沿触发
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;//使能
	EXTI_Init(&EXTI_InitStructure);
	
	/* NVIC打开外部中断0的通道，并为它配置优先级 */
	NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;//中断号
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x06;//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;//响应(子)优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;//打开该通道
	NVIC_Init(&NVIC_InitStructure);
	
	//初始化
	TP_RST=1;
#endif
}

/**
  * @brief  触摸屏单字节写操作
  * @param  addr: 寄存器地址
  * @param  data: 待写入数据指针
  */
void tp_send_byte(uint8_t addr, uint8_t* data)
{
    tp_i2c_start();
    tp_i2c_send_byte(0x2A); tp_i2c_wait_ack();  // 设备地址+写
    tp_i2c_send_byte(addr); tp_i2c_wait_ack();  // 寄存器地址
    tp_i2c_send_byte(*data); tp_i2c_wait_ack(); // 数据
    tp_i2c_stop();
}

/**
  * @brief  触摸屏单字节读操作
  * @param  addr: 寄存器地址
  * @param  data: 数据接收指针
  */
void tp_recv_byte(uint8_t addr, uint8_t* data)
{
    tp_i2c_start();
    tp_i2c_send_byte(0x2A); tp_i2c_wait_ack();  // 设备地址+写
    tp_i2c_send_byte(addr); tp_i2c_wait_ack();  // 寄存器地址
    tp_i2c_start();
    tp_i2c_send_byte(0x2B); tp_i2c_wait_ack();  // 设备地址+读
    *data = tp_i2c_recv_byte();                // 读取数据
    tp_i2c_ack(1);                             // NACK结束
    tp_i2c_stop();
}

/**
  * @brief  触摸屏多字节读操作
  * @param  addr: 起始寄存器地址
  * @param  data: 数据接收缓冲区
  * @param  len: 读取数据长度
  */
void tp_recv(uint8_t addr, uint8_t* data, uint32_t len)
{
    uint8_t *p = data;
    
    /* 发送地址阶段 */
    tp_i2c_start();
    tp_i2c_send_byte(0x2A); tp_i2c_wait_ack();
    tp_i2c_send_byte(addr); tp_i2c_wait_ack();
    
    /* 重新启动读模式 */
    tp_i2c_start();
    tp_i2c_send_byte(0x2B); tp_i2c_wait_ack();
    
    /* 连续读取数据 */
    len = len - 1;
    while(len--) {
        *p = tp_i2c_recv_byte();
        tp_i2c_ack(0);  // ACK继续
        p++;
    }
    
    /* 最后一个字节NACK结束 */
    *p = tp_i2c_recv_byte();
    tp_i2c_ack(1);
    
    tp_i2c_stop();
}

/**
  * @brief  触摸屏硬件复位
  * @note   产生复位脉冲序列
  */
void tp_reset(void)
{
    TP_RST = 0;
    delay_init_ms(10);
    
    TP_RST = 1;
    delay_init_ms(60);
}

/**
  * @brief  触摸屏初始化
  * @note   检测设备ID并打印固件版本
  */
void tp_init(void)
{
    uint8_t ChipID = 0;
    uint8_t FwVersion = 0;
    tp_lowlevel_init();      // 硬件初始化
    tp_reset();              // 复位设备
    /* 读取设备信息 */
    tp_recv_byte(0xA7, &ChipID);
    tp_recv_byte(0xA9, &FwVersion);
    printf("ChipID:%02X\r\n", ChipID);
	/*	
		芯片 ID
		CST716 : 0x20
		CST816S : 0xB4
		CST816T : 0xB5
		CST816D : 0xB6	
	
	*/
    printf("FwVersion:%02X\r\n", FwVersion);
}

/**
  * @brief  获取当前触摸点数
  * @return 触摸点数(0-5)
  */
uint8_t tp_finger_num_get(void)
{
    return g_tp_finger_num;
}

/**
  * @brief  读取触摸坐标和手势
  * @param  screen_x: X坐标输出指针
  * @param  screen_y: Y坐标输出指针
  * @return 手势类型(见注释定义)
  */
uint8_t tp_read(uint16_t *screen_x, uint16_t *screen_y)
{
    uint8_t buf[7];
    uint16_t x = 0, y = 0, tmp;
    
    /* 读取7字节触摸数据 */
    tp_recv(0, buf, 7);
    
    /* 解析原始坐标 */
    x = (uint16_t)((buf[3] & 0x0F) << 8) | buf[4];
    y = (uint16_t)((buf[5] & 0x0F) << 8) | buf[6];    

    g_tp_finger_num = buf[2];  // 更新触摸点数

    /* 坐标有效性检查 */
    if((x < g_lcd_width) && (y < g_lcd_height)) {
        /* 根据屏幕方向调整坐标 */
        switch(lcd_get_direction()) {
            case 1:  // 90度
                tmp = x;
                x = y;
                y = g_lcd_height - tmp;        
                break;
                
            case 2:  // 180度
                x = g_lcd_width - x;
                y = g_lcd_height - y;        
                break;
                
            case 3:  // 270度
                tmp = y;
                y = x;
                x = g_lcd_width - tmp;                    
                break;
        }
        
        *screen_x = x;
        *screen_y = y;
        
        /* 返回手势类型 */
		/*
			0x00：无手势
			0x01：下滑
			0x02：上滑
			0x03：左滑
			0x04：右滑
			0x05：单击
			0x0B：双击
			0x0C：长按		
		*/
        return buf[1];
    }   
    
    return 0;  // 无效坐标
}

/* 中断服务函数区 */
#if TP_PIN_DEF == TP_PIN_DEF_1
/**
  * @brief  外部中断10-15服务函数
  * @note   处理触摸屏中断事件
  */
void EXTI15_10_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line12) != RESET) {
        g_tp_event = 1;  // 设置触摸事件标志
        
        /* 注：此处仅设置标志，实际坐标读取在主循环处理
           以降低中断处理时间，避免影响其他实时任务 */
        
        EXTI_ClearITPendingBit(EXTI_Line12);  // 清除中断标志
    }
}
#endif

#if TP_PIN_DEF == TP_PIN_DEF_2
/**
  * @brief  外部中断5-9服务函数
  * @note   处理触摸屏中断事件
  */
void EXTI9_5_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line8) != RESET) {
        g_tp_event = 1;  // 设置触摸事件标志
        /* tp_read在中断调用实时性会更好，但会导致其他中断延迟 */
		//tp_read(&g_tp_x,&g_tp_y);
		  
		/* 清除外部中断8的标志位，告诉CPU已经处理完毕 */
        EXTI_ClearITPendingBit(EXTI_Line8);  // 清除中断标志
    }
}
#endif
