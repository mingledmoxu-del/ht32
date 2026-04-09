#ifndef __OLED_H
#define __OLED_H

#include "ht32.h"

/* 引脚定义 */
#define OLED_SCL_GPIO_PORT       HT_GPIOC
#define OLED_SCL_GPIO_PIN        GPIO_PIN_12
#define OLED_SDA_GPIO_PORT       HT_GPIOC
#define OLED_SDA_GPIO_PIN        GPIO_PIN_13

/* 软件I2C宏定义 */
#define OLED_SCL_H()  GPIO_WriteOutBits(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, SET)
#define OLED_SCL_L()  GPIO_WriteOutBits(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, RESET)
#define OLED_SDA_H()  GPIO_WriteOutBits(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, SET)
#define OLED_SDA_L()  GPIO_WriteOutBits(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, RESET)

/* 函数声明 */
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t y, char chr);
void OLED_ShowString(uint8_t x, uint8_t y, char *str);
void OLED_SetCursor(uint8_t x, uint8_t y);
void OLED_WriteCmd(uint8_t cmd);
void OLED_WriteData(uint8_t data);

#endif
