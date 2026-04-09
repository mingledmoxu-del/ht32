#ifndef __KEY_H
#define __KEY_H

#include "ht32.h"

/* 按键枚举定义 */
typedef enum {
    KEY_NONE = 0,
    KEY1,
    KEY2,
    KEY3,
    KEY4
} KEY_Enum;

/* 函数声明 */
void Key_Init(void);
KEY_Enum Key_GetNum(void);

#endif
