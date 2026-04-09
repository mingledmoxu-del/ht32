#ifndef __WEIGHT_H
#define __WEIGHT_H

#include "ht32.h"

/* 引脚定义 (USART1) */
#define WEIGHT_TX_GPIO_PORT     HT_GPIOA
#define WEIGHT_TX_GPIO_PIN      GPIO_PIN_4
#define WEIGHT_RX_GPIO_PORT     HT_GPIOA
#define WEIGHT_RX_GPIO_PIN      GPIO_PIN_5

/* 称重数据结构 */
typedef struct {
    int32_t weight_dec; // 0.1g 为单位
    uint8_t status;     // 状态码 (0xFC类型)
    uint8_t is_ready;   // 数据是否更新
} Weight_Data_Typedef;

/* 函数声明 */
void Weight_Init(void);
uint8_t Weight_GetResult(Weight_Data_Typedef *data);
void Weight_Zero(void);
void Weight_GetRaw8(uint8_t *buf);

#endif
