//#include "includes.h"
#include "tft.h"
/*
CS-PG6
SCK-PB3
SPI1-PB5
RST-PG8
DC-PG7
BLK-PB4
*/

extern lv_disp_drv_t *g_disp_drvp;

/* LCD全局变量定义 */
uint32_t g_lcd_width = LCD_WIDTH;   // LCD显示宽度(像素)
uint32_t g_lcd_height = LCD_HEIGHT; // LCD显示高度(像素)
uint32_t g_lcd_direction = 0;       // LCD显示方向(0-3)

/**
 * @brief  通过SPI1发送单字节数据
 * @param  byte: 待发送的数据字节
 * @note   支持硬件SPI和软件模拟SPI两种模式
 */
void spi1_send_byte(uint8_t byte)
{
#if LCD_SOFT_SPI_ENABLE
    /* 软件模拟SPI模式 */
    unsigned char counter;
    for (counter = 0; counter < 8; counter++)
    {
        SPI_SCK_0; // 时钟线拉低
        if ((byte & 0x80) == 0)
        {
            SPI_SDA_0; // 发送bit0
        }
        else
        {
            SPI_SDA_1; // 发送bit1
        }
        byte = byte << 1; // 左移准备下一位
        SPI_SCK_1;        // 时钟线拉高产生上升沿
    }
    SPI_SCK_0; // 时钟线恢复低电平
#else
    /* 硬件SPI模式 */
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET)
        ;                         // 等待发送缓冲区空
    SPI_I2S_SendData(SPI1, byte); // 发送数据

    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET)
        ;                      // 等待接收完成
    SPI_I2S_ReceiveData(SPI1); // 清除接收标志
#endif
}

/**
 * @brief  发送LCD命令
 * @param  cmd: 待发送的命令字节
 */
void lcd_send_cmd(uint8_t cmd)
{
    SPI_CS_0;            // 片选使能
    LCD_DC_0;            // 设置为命令模式
    spi1_send_byte(cmd); // 发送命令
    SPI_CS_1;            // 片选禁用
}

/**
 * @brief  发送LCD数据
 * @param  dat: 待发送的数据字节
 */
void lcd_send_data(uint8_t dat)
{
    SPI_CS_0;            // 片选使能
    LCD_DC_1;            // 设置为数据模式
    spi1_send_byte(dat); // 发送数据
    SPI_CS_1;            // 片选禁用
}

/**
 * @brief  设置LCD显示区域
 * @param  x_s: 起始X坐标
 * @param  y_s: 起始Y坐标
 * @param  x_e: 结束X坐标
 * @param  y_e: 结束Y坐标
 * @note   会根据当前显示方向自动调整偏移量
 */
void lcd_addr_set(uint32_t x_s, uint32_t y_s, uint32_t x_e, uint32_t y_e)
{
    /* 根据显示方向应用偏移量 */
    if (lcd_get_direction() == 0 || lcd_get_direction() == 2)
    {
        y_s += Y_OFFSET;
        y_e += Y_OFFSET;
    }

    if (lcd_get_direction() == 1 || lcd_get_direction() == 3)
    {
        x_s += X_OFFSET;
        x_e += X_OFFSET;
    }

    /* 设置列地址范围 */
    lcd_send_cmd(0x2A);      // 列地址设置命令
    lcd_send_data(x_s >> 8); // 起始列高8位
    lcd_send_data(x_s);      // 起始列低8位
    lcd_send_data(x_e >> 8); // 结束列高8位
    lcd_send_data(x_e);      // 结束列低8位

    /* 设置行地址范围 */
    lcd_send_cmd(0x2B);      // 行地址设置命令
    lcd_send_data(y_s >> 8); // 起始行高8位
    lcd_send_data(y_s);      // 起始行低8位
    lcd_send_data(y_e >> 8); // 结束行高8位
    lcd_send_data(y_e);      // 结束行低8位

    lcd_send_cmd(0x2C); // 存储器写命令
}

/**
 * @brief  LCD填充矩形区域
 * @param  x_s: 起始X坐标
 * @param  y_s: 起始Y坐标
 * @param  x_len: 矩形宽度
 * @param  y_len: 矩形高度
 * @param  color: 填充颜色(RGB565格式)
 */
void lcd_fill(uint32_t x_s, uint32_t y_s, uint32_t x_len, uint32_t y_len, uint32_t color)
{
    uint32_t x, y;

    /* 设置显示区域 */
    lcd_addr_set(x_s, y_s, x_s + x_len - 1, y_s + y_len - 1);

    /* 逐像素填充颜色 */
    for (y = y_s; y < y_s + y_len; y++)
    {
        for (x = x_s; x < x_s + x_len; x++)
        {
            lcd_send_data(color >> 8); // 发送颜色高字节
            lcd_send_data(color);      // 发送颜色低字节
        }
    }
}

/**
 * @brief  清屏函数
 * @param  color: 填充颜色(RGB565格式)
 */
void lcd_clear(uint32_t color)
{
    lcd_fill(0, 0, g_lcd_width, g_lcd_height, color);
}

/**
 * @brief  显示图片
 * @param  x_s: 起始X坐标
 * @param  y_s: 起始Y坐标
 * @param  width: 图片宽度
 * @param  height: 图片高度
 * @param  pic: 图片数据指针(RGB565格式)
 */
void lcd_draw_picture(uint32_t x_s, uint32_t y_s, uint32_t width, uint32_t height, const uint8_t *pic)
{
    const uint8_t *p = pic;
    uint32_t i = 0;

    /* 设置显示区域 */
    lcd_addr_set(x_s, y_s, x_s + width - 1, y_s + height - 1);

    /* 发送图片数据 */
    for (i = 0; i < width * height * 2; i += 2)
    {
        lcd_send_data(p[i]);     // 发送像素高字节
        lcd_send_data(p[i + 1]); // 发送像素低字节
    }
}

/**
 * @brief  显示ASCII字符
 * @param  x: 起始X坐标
 * @param  y: 起始Y坐标
 * @param  ch: 要显示的字符
 * @param  fc: 前景色(RGB565)
 * @param  bc: 背景色(RGB565)
 * @param  font_size: 字体大小(12/16/24/32)
 * @param  mode: 显示模式(0:覆盖模式,1:叠加模式)
 */
void lcd_show_char(uint32_t x, uint32_t y, uint8_t ch, uint32_t fc, uint32_t bc, uint32_t font_size, uint32_t mode)
{
    u8 temp, sizex, t, m = 0;
    u16 i, TypefaceNum; // 字符点阵数据大小
    u16 x0 = x;         // 保存原始X坐标

    sizex = font_size / 2; // 计算字符宽度

    // 计算字符点阵数据大小(字节)
    TypefaceNum = (sizex / 8 + ((sizex % 8) ? 1 : 0)) * font_size;

    ch = ch - ' '; // 计算ASCII码偏移

    // 设置显示区域
    lcd_addr_set(x, y, x + sizex - 1, y + font_size - 1);

    // 遍历字符点阵数据
    for (i = 0; i < TypefaceNum; i++)
    {
        // 根据字体大小获取点阵数据
        if (font_size == 12)
            temp = ascii_1206[ch][i]; // 12x6字体
        else if (font_size == 16)
            temp = ascii_1608[ch][i]; // 16x8字体
        else if (font_size == 24)
            temp = ascii_2412[ch][i]; // 24x12字体
        else if (font_size == 32)
            temp = ascii_3216[ch][i]; // 32x16字体
        else
            return;

        // 逐位处理点阵数据
        for (t = 0; t < 8; t++)
        {
            if (!mode)
            { // 非叠加模式
                if (temp & (0x01 << t))
                { // 前景色像素
                    lcd_send_data(fc >> 8);
                    lcd_send_data(fc);
                }
                else
                { // 背景色像素
                    lcd_send_data(bc >> 8);
                    lcd_send_data(bc);
                }
                m++;
                if (m % sizex == 0)
                { // 一行处理完毕
                    m = 0;
                    break;
                }
            }
            else
            { // 叠加模式
                if (temp & (0x01 << t))
                    lcd_draw_point(x, y, fc); // 只绘制前景色像素
                x++;
                if ((x - x0) == sizex)
                { // 一行处理完毕
                    x = x0;
                    y++;
                    break;
                }
            }
        }
    }
}

/**
 * @brief  显示字符串
 * @param  x: 起始X坐标
 * @param  y: 起始Y坐标
 * @param  p: 字符串指针
 * @param  fc: 前景色(RGB565)
 * @param  bc: 背景色(RGB565)
 * @param  font_size: 字体大小(12/16/24/32)
 * @param  mode: 显示模式(0:覆盖模式,1:叠加模式)
 */
void lcd_show_string(u16 x, u16 y, const u8 *p, u16 fc, u16 bc, u8 font_size, u8 mode)
{
    while (*p != '\0')
    {
        lcd_show_char(x, y, *p, fc, bc, font_size, mode); // 显示单个字符
        x += font_size / 2;                               // 移动X坐标
        p++;                                              // 指向下一个字符
    }
}

/**
 * @brief  计算幂次方
 * @param  m: 底数
 * @param  n: 指数
 * @return 计算结果
 */
u32 mypow(u8 m, u8 n)
{
    u32 result = 1;
    while (n--)
        result *= m;
    return result;
}

/**
 * @brief  显示整数变量
 * @param  x: 起始X坐标
 * @param  y: 起始Y坐标
 * @param  num: 要显示的整数
 * @param  len: 显示位数
 * @param  fc: 前景色(RGB565)
 * @param  bc: 背景色(RGB565)
 * @param  font_size: 字体大小(12/16/24/32)
 */
void lcd_show_integer(uint32_t x, uint32_t y, uint32_t num, uint32_t len, uint32_t fc, uint32_t bc, uint32_t font_size)
{
    u8 t, temp;
    u8 enshow = 0; // 前导零不显示标志
    u8 sizex = font_size / 2;

    // 逐位处理数字
    for (t = 0; t < len; t++)
    {
        temp = (num / mypow(10, len - t - 1)) % 10; // 获取当前位数字

        // 处理前导零
        if (enshow == 0 && t < (len - 1))
        {
            if (temp == 0)
            { // 前导零显示空格
                lcd_show_char(x + t * sizex, y, ' ', fc, bc, font_size, 0);
                continue;
            }
            else
            {
                enshow = 1; // 遇到非零数字，后续零都显示
            }
        }

        // 显示数字字符
        lcd_show_char(x + t * sizex, y, temp + 48, fc, bc, font_size, 0);
    }
}

/**
 * @brief  显示浮点数变量(保留两位小数)
 * @param  x: 起始X坐标
 * @param  y: 起始Y坐标
 * @param  num: 要显示的浮点数
 * @param  len: 显示位数(包含小数点)
 * @param  fc: 前景色(RGB565)
 * @param  bc: 背景色(RGB565)
 * @param  font_size: 字体大小(12/16/24/32)
 */
void lcd_show_float(uint32_t x, uint32_t y, float num, uint32_t len, uint32_t fc, uint32_t bc, uint32_t font_size)
{
    uint32_t t, temp, sizex;
    uint32_t num1;

    sizex = font_size / 2;
    num1 = num * 100; // 转换为整数处理

    // 逐位处理数字
    for (t = 0; t < len; t++)
    {
        temp = (num1 / mypow(10, len - t - 1)) % 10; // 获取当前位数字

        // 处理小数点位置
        if (t == (len - 2))
        {
            lcd_show_char(x + (len - 2) * sizex, y, '.', fc, bc, font_size, 0);
            t++;
            len += 1;
        }

        // 显示数字字符
        lcd_show_char(x + t * sizex, y, temp + 48, fc, bc, font_size, 0);
    }
}

/**
 * @brief  LCD初始化(ST7789V2控制器)
 */
void lcd_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    SPI_InitTypeDef SPI_InitStructure;

#if LCD_SOFT_SPI_ENABLE
    /* 软件SPI模式初始化 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD | RCC_AHB1Periph_GPIOE, ENABLE);

    // 初始化SPI控制引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;      // 输出模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 高速模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;   // 无上下拉
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // 初始化其他控制引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_9 | GPIO_Pin_11 | GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
#else
    /* 硬件SPI模式初始化 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOG, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

    // 配置SPI引脚(SCK=PB3, MOSI=PB5)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;       // 复用功能模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 高速模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;   // 无上下拉
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 配置其他控制引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;	 //输出模式
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8;
    GPIO_Init(GPIOG, &GPIO_InitStructure);

    // 引脚复用配置
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_SPI1);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_SPI1);

    // 关闭SPI1准备配置
    SPI_Cmd(SPI1, DISABLE);

    // 配置SPI参数
    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex; // 全双工模式
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;                      // 主机模式
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;                  // 8位数据
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;                        // 时钟极性
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;                       // 时钟相位
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;                          // 软件控制NSS
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_2; // 2分频
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;                 // MSB优先
    SPI_InitStructure.SPI_CRCPolynomial = 0;                           // 禁用CRC
    SPI_Init(SPI1, &SPI_InitStructure);                                // 初始化SPI1

    // 启用SPI1
    SPI_Cmd(SPI1, ENABLE);
#endif

    // 背光控制(低电平点亮)
    LCD_BLK_1;

    // 硬件复位序列
    SPI_SCK_0;
    SPI_SCK_1; // 特别注意的时序要求
    LCD_RST_0;
    delay_init_ms(100);
    LCD_RST_1;
    delay_init_ms(100);

    // 发送初始化命令序列
    lcd_send_cmd(0x11); // Sleep Out命令
    delay_init_ms(120);      // 等待120ms

    // ST7789V帧率设置
    lcd_send_cmd(0x3A);  // 颜色模式设置
    lcd_send_data(0x05); // 65K色模式

    lcd_send_cmd(0xC5); // VCOM设置
    lcd_send_data(0x1A);

    lcd_send_cmd(0x36);  // 显示方向设置
    lcd_send_data(0x00); // 默认方向

    // 帧率设置
    lcd_send_cmd(0xB2); // Porch设置
    lcd_send_data(0x05);
    lcd_send_data(0x05);
    lcd_send_data(0x00);
    lcd_send_data(0x33);
    lcd_send_data(0x33);

    lcd_send_cmd(0xB7);  // Gate控制
    lcd_send_data(0x05); // 12.2v -10.43v

    // 电源设置
    lcd_send_cmd(0xBB); // VCOM设置
    lcd_send_data(0x3F);

    lcd_send_cmd(0xC0); // 电源控制1
    lcd_send_data(0x2C);

    lcd_send_cmd(0xC2); // VDV和VRH命令使能
    lcd_send_data(0x01);

    lcd_send_cmd(0xC3);  // VRH设置
    lcd_send_data(0x0F); // 4.3+(vcom+vcom offset+vdv)

    lcd_send_cmd(0xC4);  // VDV设置
    lcd_send_data(0x20); // 0v

    lcd_send_cmd(0xC6);  // 普通模式帧率控制
    lcd_send_data(0X01); // 111Hz

    lcd_send_cmd(0xD0); // 电源控制1
    lcd_send_data(0xA4);
    lcd_send_data(0xA1);

    lcd_send_cmd(0xE8); // 电源控制1
    lcd_send_data(0x03);

    lcd_send_cmd(0xE9); // 均衡时间控制
    lcd_send_data(0x09);
    lcd_send_data(0x09);
    lcd_send_data(0x08);

    // Gamma设置
    lcd_send_cmd(0xE0); // 正极性Gamma
    lcd_send_data(0xD0);
    lcd_send_data(0x05);
    lcd_send_data(0x09);
    lcd_send_data(0x09);
    lcd_send_data(0x08);
    lcd_send_data(0x14);
    lcd_send_data(0x28);
    lcd_send_data(0x33);
    lcd_send_data(0x3F);
    lcd_send_data(0x07);
    lcd_send_data(0x13);
    lcd_send_data(0x14);
    lcd_send_data(0x28);
    lcd_send_data(0x30);

    lcd_send_cmd(0xE1); // 负极性Gamma
    lcd_send_data(0xD0);
    lcd_send_data(0x05);
    lcd_send_data(0x09);
    lcd_send_data(0x09);
    lcd_send_data(0x08);
    lcd_send_data(0x03);
    lcd_send_data(0x24);
    lcd_send_data(0x32);
    lcd_send_data(0x32);
    lcd_send_data(0x3B);
    lcd_send_data(0x14);
    lcd_send_data(0x13);
    lcd_send_data(0x28);
    lcd_send_data(0x2F);

    lcd_send_cmd(0x21); // 反色显示

    lcd_send_cmd(0x29); // 开启显示
}

/**
 * @brief  显示中文字符
 * @param  x: 起始X坐标
 * @param  y: 起始Y坐标
 * @param  no: 汉字在字库中的索引
 * @param  fc: 前景色(RGB565)
 * @param  bc: 背景色(RGB565)
 * @param  font_size: 字体大小(16/24/32)
 */
void lcd_show_chn(uint32_t x, uint32_t y, uint8_t no, uint32_t fc, uint32_t bc, uint32_t font_size)
{
    uint32_t i, j;
    uint8_t tmp;

    // 设置显示区域
    lcd_addr_set(x, y, x + font_size - 1, y + font_size - 1);

    // 遍历字模数据
    for (i = 0; i < (font_size * font_size / 8); i++)
    {
        // 根据字体大小获取字模数据
        if (font_size == 16)
            tmp = chinese_tbl_16[no][i];
        if (font_size == 24)
            tmp = chinese_tbl_24[no][i];
        if (font_size == 32)
            tmp = chinese_tbl_32[no][i];

        // 逐位处理字模数据
        for (j = 0; j < 8; j++)
        {
            if (tmp & (1 << j))
            { // 前景色像素
                lcd_send_data(fc >> 8);
                lcd_send_data(fc);
            }
            else
            { // 背景色像素
                lcd_send_data(bc >> 8);
                lcd_send_data(bc);
            }
        }
    }
}

/**
 * @brief  绘制单个像素点
 * @param  x: X坐标
 * @param  y: Y坐标
 * @param  color: 像素颜色(RGB565)
 */
void lcd_draw_point(uint32_t x, uint32_t y, uint32_t color)
{
    // 设置像素点位置
    lcd_addr_set(x, y, x, y);

    // 发送像素颜色
    lcd_send_data(color >> 8);
    lcd_send_data(color);
}

/**
 * @brief  绘制直线(Bresenham算法)
 * @param  x1: 起点X坐标
 * @param  y1: 起点Y坐标
 * @param  x2: 终点X坐标
 * @param  y2: 终点Y坐标
 * @param  color: 线条颜色(RGB565)
 */
void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t t;
    int xerr = 0, yerr = 0, delta_x, delta_y, distance;
    int incx, incy, uRow, uCol;

    delta_x = x2 - x1; // 计算X增量
    delta_y = y2 - y1; // 计算Y增量
    uRow = x1;         // 保存起点X坐标
    uCol = y1;         // 保存起点Y坐标

    // 计算X方向步进
    if (delta_x > 0)
        incx = 1; // 向右
    else if (delta_x == 0)
        incx = 0; // 垂直线
    else
    {
        incx = -1;
        delta_x = -delta_x;
    } // 向左

    // 计算Y方向步进
    if (delta_y > 0)
        incy = 1; // 向下
    else if (delta_y == 0)
        incy = 0; // 水平线
    else
    {
        incy = -1;
        delta_y = -delta_y;
    } // 向上

    // 确定基本增量轴
    if (delta_x > delta_y)
        distance = delta_x;
    else
        distance = delta_y;

    // 绘制直线
    for (t = 0; t < distance + 1; t++)
    {
        lcd_draw_point(uRow, uCol, color); // 绘制当前点

        // 误差累加
        xerr += delta_x;
        yerr += delta_y;

        // X方向调整
        if (xerr > distance)
        {
            xerr -= distance;
            uRow += incx;
        }

        // Y方向调整
        if (yerr > distance)
        {
            yerr -= distance;
            uCol += incy;
        }
    }
}

/**
 * @brief  绘制矩形框
 * @param  x1: 左上角X坐标
 * @param  y1: 左上角Y坐标
 * @param  x2: 右下角X坐标
 * @param  y2: 右下角Y坐标
 * @param  color: 边框颜色(RGB565)
 */
void lcd_draw_rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    // 绘制四条边
    lcd_draw_line(x1, y1, x2, y1, color); // 上边
    lcd_draw_line(x1, y1, x1, y2, color); // 左边
    lcd_draw_line(x1, y2, x2, y2, color); // 下边
    lcd_draw_line(x2, y1, x2, y2, color); // 右边
}

/**
 * @brief  绘制圆形(中点画圆算法)
 * @param  x0: 圆心X坐标
 * @param  y0: 圆心Y坐标
 * @param  r: 圆半径
 * @param  color: 边框颜色(RGB565)
 */
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color)
{
    int a, b;
    a = 0;
    b = r;

    // 使用八分法绘制圆
    while (a <= b)
    {
        // 绘制8个对称点
        lcd_draw_point(x0 - b, y0 - a, color); // 第3象限
        lcd_draw_point(x0 + b, y0 - a, color); // 第4象限
        lcd_draw_point(x0 - a, y0 + b, color); // 第2象限
        lcd_draw_point(x0 - a, y0 - b, color); // 第1象限
        lcd_draw_point(x0 + b, y0 + a, color); // 第8象限
        lcd_draw_point(x0 + a, y0 - b, color); // 第5象限
        lcd_draw_point(x0 + a, y0 + b, color); // 第7象限
        lcd_draw_point(x0 - b, y0 + a, color); // 第6象限

        a++;
        // 判断是否需要调整半径
        if ((a * a + b * b) > (r * r))
        {
            b--;
        }
    }
}

/**
 * @brief  设置LCD显示方向
 * @param  dir: 方向参数(0-3)
 * @note   0: 0度, 1: 90度, 2: 180度, 3: 270度
 */
void lcd_set_direction(uint32_t dir)
{
    g_lcd_direction = dir;

    /* 0度方向 */
    if (dir == 0)
    {
        lcd_send_cmd(0x36);
        lcd_send_data(0x00);
        g_lcd_width = LCD_WIDTH;
        g_lcd_height = LCD_HEIGHT;
    }

    /* 90度方向 */
    if (dir == 1)
    {
        lcd_send_cmd(0x36);
        lcd_send_data((1 << 6) | (1 << 5) | (1 << 4));
        g_lcd_width = LCD_HEIGHT;
        g_lcd_height = LCD_WIDTH;
    }

    /* 180度方向 */
    if (dir == 2)
    {
        lcd_send_cmd(0x36);
        lcd_send_data((1 << 7) | (1 << 6));
        g_lcd_width = LCD_WIDTH;
        g_lcd_height = LCD_HEIGHT;
    }

    /* 270度方向 */
    if (dir == 3)
    {
        lcd_send_cmd(0x36);
        lcd_send_data((1 << 7) | (0 << 6) | (1 << 5) | (1 << 4));
        g_lcd_width = LCD_HEIGHT;
        g_lcd_height = LCD_WIDTH;
    }
}

/**
 * @brief  获取当前LCD显示方向
 * @return 当前方向(0-3)
 */
uint32_t lcd_get_direction(void)
{
    return g_lcd_direction;
}

/**
 * @brief  SPI1 DMA发送初始化
 * @param  DMA_Memory0BaseAddr: 内存基地址
 * @param  DMA_BufferSize: 传输数据量
 * @param  DMA_MemoryDataSize: 内存数据宽度
 * @param  DMA_MemoryInc: 内存地址增量模式
 */
void spi1_tx_dma_init(uint32_t DMA_Memory0BaseAddr, uint16_t DMA_BufferSize,
                      uint32_t DMA_MemoryDataSize, uint32_t DMA_MemoryInc)
{
    NVIC_InitTypeDef NVIC_InitStructure;
    DMA_InitTypeDef DMA_InitStructure;

    // 使能DMA2时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    // 复位DMA2 Stream3
    DMA_DeInit(DMA2_Stream3);

    // 等待DMA可配置
    while (DMA_GetCmdStatus(DMA2_Stream3) != DISABLE)
        ;

    /* 配置DMA Stream */
    DMA_InitStructure.DMA_Channel = DMA_Channel_3;                          // 通道3(SPI1)
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&SPI1->DR;         // 外设地址(SPI数据寄存器)
    DMA_InitStructure.DMA_Memory0BaseAddr = DMA_Memory0BaseAddr;            // 内存基地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;                 // 内存到外设模式
    DMA_InitStructure.DMA_BufferSize = DMA_BufferSize;                      // 传输数据量
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;        // 外设地址不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc;                        // 内存地址递增模式
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; // 外设数据宽度:8位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize;              // 内存数据宽度
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                           // 普通模式(非循环)
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;                     // 高优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Enable;                   // 使能FIFO模式
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;           // FIFO阈值
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;             // 内存突发单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;     // 外设突发单次传输
    DMA_Init(DMA2_Stream3, &DMA_InitStructure);

    // 清除传输完成标志
    DMA_ClearFlag(DMA2_Stream3, DMA_FLAG_TCIF3);
    // 使能DMA流
    DMA_Cmd(DMA2_Stream3, ENABLE);

    /* 配置传输完成中断  */
    DMA_ITConfig(DMA2_Stream3, DMA_IT_TC, ENABLE);

    // 配置NVIC中断
    NVIC_InitStructure.NVIC_IRQChannel = DMA2_Stream3_IRQn;   // DMA2流3中断
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0; // 抢占优先级0
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;        // 子优先级2
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;           // 使能中断通道
    NVIC_Init(&NVIC_InitStructure);                           // 初始化NVIC
}

/**
  * @brief  启动DMA传输
  * @note   使能DMA流开始数据传输
  */
void spi1_tx_dma_start(void)
{
    DMA_Cmd(DMA2_Stream3, ENABLE);  // 使能指定DMA流
}

/**
  * @brief  停止DMA传输
  * @note   禁用DMA流终止数据传输
  */
void spi1_tx_dma_stop(void)
{
    DMA_Cmd(DMA2_Stream3, DISABLE);  // 禁用指定DMA流
}

/**
  * @brief  DMA传输完成中断服务函数
  * @note   处理传输完成中断，释放片选信号
  */
//void DMA2_Stream3_IRQHandler(void)
//{
//    /* 检查传输完成中断标志 */
//    if(DMA_GetITStatus(DMA2_Stream3, DMA_IT_TCIF3)) {
//        /* 清除中断标志位 */
//        DMA_ClearITPendingBit(DMA2_Stream3, DMA_IT_TCIF3);
//        
//        /* 传输完成操作 */
//        SPI_CS_1;  // 拉高片选信号，结束传输
//    }
//}

void DMA2_Stream3_IRQHandler(void)
{
    /* DMA 发送完成 */
    if (DMA_GetITStatus(DMA2_Stream3, DMA_IT_TCIF3))
    {
        /* 清除DMA发送完成标志 */
        DMA_ClearITPendingBit(DMA2_Stream3, DMA_IT_TCIF3);
        
        /* 拉高显示屏的CS引脚，数据发送完毕 */
        SPI_CS_1;
        
        /* 显示刷新就绪 */
        lv_disp_flush_ready(g_disp_drvp);
    }
}

