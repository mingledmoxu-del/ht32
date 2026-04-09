#include "PIR.h"

/* 初始化PIR输入和PC14报警LED */
void PIR_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
    CKCUClock.Bit.PC = 1;
    CKCUClock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    /* 配置引脚复用模式为GPIO */
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_0, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_14, AFIO_MODE_1);

    /* 配置PIR输入口 (PC0) */
    GPIO_DirectionConfig(PIR_INPUT_GPIO_PORT, PIR_INPUT_GPIO_PIN, GPIO_DIR_IN);
    GPIO_InputConfig(PIR_INPUT_GPIO_PORT, PIR_INPUT_GPIO_PIN, ENABLE);
    GPIO_PullResistorConfig(PIR_INPUT_GPIO_PORT, PIR_INPUT_GPIO_PIN, GPIO_PR_DOWN); // 下拉，防止浮空
    
    /* 配置报警LED口 (PC14) */
    GPIO_DirectionConfig(ALARM_LED_GPIO_PORT, ALARM_LED_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_ClearOutBits(ALARM_LED_GPIO_PORT, ALARM_LED_GPIO_PIN); // 默认熄灭
}

/* 检查是否检测到人体活动 */
uint8_t PIR_IsDetected(void)
{
    // 如果PC0检测到高电平，说明有人
    if (GPIO_ReadInBit(PIR_INPUT_GPIO_PORT, PIR_INPUT_GPIO_PIN) == SET)
    {
        return 1;
    }
    return 0;
}

/* 控制LED亮灭 */
void PIR_Control_LED(uint8_t state)
{
    if (state) 
        GPIO_SetOutBits(ALARM_LED_GPIO_PORT, ALARM_LED_GPIO_PIN);
    else 
        GPIO_ClearOutBits(ALARM_LED_GPIO_PORT, ALARM_LED_GPIO_PIN);
}
