#ifndef __DS1302_H
#define __DS1302_H

#include "ht32.h"

#define DS1302_CLK_GPIO_PORT    HT_GPIOC
#define DS1302_CLK_GPIO_PIN     GPIO_PIN_5

#define DS1302_DAT_GPIO_PORT    HT_GPIOA
#define DS1302_DAT_GPIO_PIN     GPIO_PIN_6

#define DS1302_RST_GPIO_PORT    HT_GPIOC
#define DS1302_RST_GPIO_PIN     GPIO_PIN_4

typedef struct
{
    uint16_t year;
    uint8_t  month;
    uint8_t  date;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
    uint8_t  day;
} DS1302_Time_Typedef;

void DS1302_Init(void);
void DS1302_WriteByte(uint8_t addr, uint8_t dat);
uint8_t DS1302_ReadByte(uint8_t addr);
void DS1302_SetTime(DS1302_Time_Typedef *time);
void DS1302_GetTime(DS1302_Time_Typedef *time);

#endif
