#include "Motor.h"
#include "BFTM0.h"

/* 
 * 毫秒级延时 (使用系统定时器 bftm0_ct)
 */
static void Motor_DelayMs(uint32_t ms)
{
    uint32_t start = bftm0_ct;
    while((bftm0_ct - start) < ms);
}

/* 
 * 设置四相电平 
 */
static void Motor_SetPhase(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4)
{
    GPIO_WriteOutBits(MOTOR_IN1_GPIO_PORT, MOTOR_IN1_GPIO_PIN, in1 ? SET : RESET);
    GPIO_WriteOutBits(MOTOR_IN2_GPIO_PORT, MOTOR_IN2_GPIO_PIN, in2 ? SET : RESET);
    GPIO_WriteOutBits(MOTOR_IN3_GPIO_PORT, MOTOR_IN3_GPIO_PIN, in3 ? SET : RESET);
    GPIO_WriteOutBits(MOTOR_IN4_GPIO_PORT, MOTOR_IN4_GPIO_PIN, in4 ? SET : RESET);
}

void Motor_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
    CKCUClock.Bit.PA   = 1;
    CKCUClock.Bit.PB   = 1;
    CKCUClock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    /* 配置为 GPIO 模式 */
    AFIO_GPxConfig(GPIO_PB, AFIO_PIN_0, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_1, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_2, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_3, AFIO_MODE_1);

    /* 设置为输出 */
    GPIO_DirectionConfig(MOTOR_IN1_GPIO_PORT, MOTOR_IN1_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_DirectionConfig(MOTOR_IN2_GPIO_PORT, MOTOR_IN2_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_DirectionConfig(MOTOR_IN3_GPIO_PORT, MOTOR_IN3_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_DirectionConfig(MOTOR_IN4_GPIO_PORT, MOTOR_IN4_GPIO_PIN, GPIO_DIR_OUT);

    Motor_Stop();
}

void Motor_Stop(void)
{
    Motor_SetPhase(0, 0, 0, 0);
}

/* 8 拍半步驱动 (更平滑) */
void Motor_StepHalf(MotorDir_TypeDef dir, uint16_t step_count, uint16_t step_delay_ms)
{
    static const uint8_t seq[8][4] = {
        {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
        {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
    };
    static uint8_t idx = 0;
    uint16_t i;

    for (i = 0; i < step_count; i++) {
        if (dir == MOTOR_DIR_CW) idx = (idx + 1) & 0x07;
        else idx = (idx + 7) & 0x07;

        Motor_SetPhase(seq[idx][0], seq[idx][1], seq[idx][2], seq[idx][3]);
        Motor_DelayMs(step_delay_ms);
    }
}

/* 4 拍全步驱动 (扭矩大) */
void Motor_StepFull(MotorDir_TypeDef dir, uint16_t step_count, uint16_t step_delay_ms)
{
    static const uint8_t seq[4][4] = {
        {1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 1, 1}, {1, 0, 0, 1}
    };
    static uint8_t idx = 0;
    uint16_t i;

    for (i = 0; i < step_count; i++) {
        if (dir == MOTOR_DIR_CW) idx = (idx + 1) & 0x03;
        else idx = (idx + 3) & 0x03;

        Motor_SetPhase(seq[idx][0], seq[idx][1], seq[idx][2], seq[idx][3]);
        Motor_DelayMs(step_delay_ms);
    }
}
