#ifndef __PROXIMITY_H
#define __PROXIMITY_H

#include "ht32.h"

/* 引脚定义 */
#define PROXIMITY_OUT_GPIO_PORT    HT_GPIOC
#define PROXIMITY_OUT_GPIO_PIN     GPIO_PIN_1

#define PROXIMITY_IN_GPIO_PORT     HT_GPIOC
#define PROXIMITY_IN_GPIO_PIN      GPIO_PIN_2

/* 函数声明 */
void Proximity_Init(void);
uint8_t Proximity_IsActive(void);
void Proximity_StartLearning(void);

#endif
