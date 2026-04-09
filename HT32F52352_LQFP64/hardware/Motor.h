#ifndef __MOTOR_H
#define __MOTOR_H

#include "ht32.h"

/* 步进电机引脚定义：IN1-PB0, IN2-PA1, IN3-PA2, IN4-PA3 */
#define MOTOR_IN1_GPIO_PORT  HT_GPIOB
#define MOTOR_IN1_GPIO_PIN   GPIO_PIN_0
#define MOTOR_IN2_GPIO_PORT  HT_GPIOA
#define MOTOR_IN2_GPIO_PIN   GPIO_PIN_1
#define MOTOR_IN3_GPIO_PORT  HT_GPIOA
#define MOTOR_IN3_GPIO_PIN   GPIO_PIN_2
#define MOTOR_IN4_GPIO_PORT  HT_GPIOA
#define MOTOR_IN4_GPIO_PIN   GPIO_PIN_3

typedef enum
{
  MOTOR_DIR_CW = 0,  /* 顺时针 */
  MOTOR_DIR_CCW      /* 逆时针 */
} MotorDir_TypeDef;

/* 函数声明 */
void Motor_Init(void);
void Motor_Stop(void);
void Motor_StepHalf(MotorDir_TypeDef dir, uint16_t step_count, uint16_t step_delay_ms);
void Motor_StepFull(MotorDir_TypeDef dir, uint16_t step_count, uint16_t step_delay_ms);

#endif
