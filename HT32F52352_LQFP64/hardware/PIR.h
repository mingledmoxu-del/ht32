#ifndef __PIR_H
#define __PIR_H

#include "ht32.h"

/* 引脚定义 */
#define PIR_INPUT_GPIO_PORT     HT_GPIOC
#define PIR_INPUT_GPIO_PIN      GPIO_PIN_0

#define ALARM_LED_GPIO_PORT     HT_GPIOC
#define ALARM_LED_GPIO_PIN      GPIO_PIN_14

/* 函数声明 */
void PIR_Init(void);
uint8_t PIR_IsDetected(void);
void PIR_Control_LED(uint8_t state);

#endif
