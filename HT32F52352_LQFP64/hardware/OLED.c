#include "OLED.h"
#include "OLED_Font.h"
#include "BFTM0.h"

/* 延时函数：增加 volatile 防止被编译器优化 */
static void Delay_us(uint32_t us)
{
    volatile uint32_t i;
    for(i=0; i<us*20; i++); // 增加倍数以确保在高速主频下稳定
}

static void Delay_ms(uint32_t ms)
{
    uint32_t start = bftm0_ct;
    while((bftm0_ct - start) < ms);
}

/* 软件I2C起始信号 */
void OLED_I2C_Start(void)
{
    OLED_SDA_H();
    OLED_SCL_H();
    Delay_us(1);
    OLED_SDA_L();
    Delay_us(1);
    OLED_SCL_L();
    Delay_us(1);
}

/* 软件I2C停止信号 */
void OLED_I2C_Stop(void)
{
    OLED_SDA_L();
    OLED_SCL_H();
    Delay_us(1);
    OLED_SDA_H();
    Delay_us(1);
}

/* 软件I2C发送一个字节 */
void OLED_I2C_SendByte(uint8_t byte)
{
    uint8_t i;
    for(i=0; i<8; i++)
    {
        if(byte & (0x80 >> i)) OLED_SDA_H();
        else OLED_SDA_L();
        Delay_us(1);
        OLED_SCL_H();
        Delay_us(1);
        OLED_SCL_L();
        Delay_us(1);
    }
    /* 应答脉冲 */
    OLED_SDA_H();
    OLED_SCL_H();
    Delay_us(1);
    OLED_SCL_L();
    Delay_us(1);
}

/* 写命令 */
void OLED_WriteCmd(uint8_t cmd)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x00); 
    OLED_I2C_SendByte(cmd);
    OLED_I2C_Stop();

    if (primask == 0U)
    {
        __enable_irq();
    }
}

/* 批量写数据：显著提升刷新效率 */
void OLED_WriteDataBlock(uint8_t *data, uint8_t len)
{
    uint8_t i;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x40); 
    for(i=0; i<len; i++)
    {
        OLED_I2C_SendByte(data[i]);
    }
    OLED_I2C_Stop();

    if (primask == 0U)
    {
        __enable_irq();
    }
}

/* 单字节写数据（保留备用） */
void OLED_WriteData(uint8_t data)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);
    OLED_I2C_SendByte(0x40);
    OLED_I2C_SendByte(data);
    OLED_I2C_Stop();

    if (primask == 0U)
    {
        __enable_irq();
    }
}

void OLED_SetCursor(uint8_t x, uint8_t y)
{
    OLED_WriteCmd(0xB0 + y); 
    OLED_WriteCmd(((x & 0xF0) >> 4) | 0x10); 
    OLED_WriteCmd(x & 0x0F); 
}

void OLED_Clear(void)
{
    uint8_t i, j;
    uint8_t blank[128] = {0};
    for(i=0; i<8; i++)
    {
        OLED_SetCursor(0, i);
        OLED_WriteDataBlock(blank, 128);
    }
}

void OLED_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
    CKCUClock.Bit.PC = 1;
    CKCUClock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_12, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_13, AFIO_MODE_1);
    GPIO_DirectionConfig(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_DirectionConfig(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, GPIO_DIR_OUT);
    
    OLED_SCL_H();
    OLED_SDA_H();

    Delay_ms(200);

    OLED_WriteCmd(0xAE); 
    OLED_WriteCmd(0x00); 
    OLED_WriteCmd(0x10); 
    OLED_WriteCmd(0x40); 
    OLED_WriteCmd(0xB0); 
    OLED_WriteCmd(0x81); 
    OLED_WriteCmd(0xFF); 
    OLED_WriteCmd(0xA1); 
    OLED_WriteCmd(0xA6); 
    OLED_WriteCmd(0xA8); 
    OLED_WriteCmd(0x3F); 
    OLED_WriteCmd(0xC8); 
    OLED_WriteCmd(0xD3); 
    OLED_WriteCmd(0x00);
    OLED_WriteCmd(0xD5); 
    OLED_WriteCmd(0x80);
    OLED_WriteCmd(0xD8); 
    OLED_WriteCmd(0x05);
    OLED_WriteCmd(0xD9); 
    OLED_WriteCmd(0xF1);
    OLED_WriteCmd(0xDA); 
    OLED_WriteCmd(0x12);
    OLED_WriteCmd(0xDB); 
    OLED_WriteCmd(0x30);
    OLED_WriteCmd(0x8D); 
    OLED_WriteCmd(0x14);
    OLED_WriteCmd(0xAF); 
    
    OLED_Clear();
}

void OLED_ShowChar(uint8_t x, uint8_t y, char chr)
{
    uint8_t c = chr - ' '; 
    OLED_SetCursor(x, y);
    /* 批量写入上半部分 8 字节 */
    OLED_WriteDataBlock((uint8_t *)&OLED_F8x16[c][0], 8);
    
    OLED_SetCursor(x, y+1);
    /* 批量写入下半部分 8 字节 */
    OLED_WriteDataBlock((uint8_t *)&OLED_F8x16[c][8], 8);
}

void OLED_ShowString(uint8_t x, uint8_t y, char *str)
{
    while(*str)
    {
        OLED_ShowChar(x, y, *str++);
        x += 8;
        if(x > 120) { x = 0; y += 2; }
    }
}
