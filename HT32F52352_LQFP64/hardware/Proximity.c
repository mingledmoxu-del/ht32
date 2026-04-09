#include "Proximity.h"
#include "BFTM0.h"

/* 延时函数 (ms) */
static void Delay_ms(uint32_t ms)
{
    uint32_t start = bftm0_ct;
    while((bftm0_ct - start) < ms);
}

/* 初始化接近感应模块 */
void Proximity_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
    CKCUClock.Bit.PC = 1;
    CKCUClock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    /* 配置 OUT 引脚 (PC1) 为输入 */
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_1, AFIO_MODE_1);
    GPIO_DirectionConfig(PROXIMITY_OUT_GPIO_PORT, PROXIMITY_OUT_GPIO_PIN, GPIO_DIR_IN);
    GPIO_InputConfig(PROXIMITY_OUT_GPIO_PORT, PROXIMITY_OUT_GPIO_PIN, ENABLE);
    GPIO_PullResistorConfig(PROXIMITY_OUT_GPIO_PORT, PROXIMITY_OUT_GPIO_PIN, GPIO_PR_DISABLE);

    /* 配置 IN 引脚 (PC2) 为输出 (学习控制) */
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_2, AFIO_MODE_1);
    GPIO_DirectionConfig(PROXIMITY_IN_GPIO_PORT, PROXIMITY_IN_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_SetOutBits(PROXIMITY_IN_GPIO_PORT, PROXIMITY_IN_GPIO_PIN); // 默认为高电平 (不触发学习)
}

/* 返回感应电平 (低电平触发) */
uint8_t Proximity_IsActive(void)
{
    // 读取 OUT 引脚电平 (PC1)
    // 如果为低电平 (RESET)，说明检测到物体靠近
    if (GPIO_ReadInBit(PROXIMITY_OUT_GPIO_PORT, PROXIMITY_OUT_GPIO_PIN) == RESET)
    {
        return 1;
    }
    return 0;
}

/* 启动感应距离学习 */
void Proximity_StartLearning(void)
{
    // 根据文档：在上电后0.5s内将IN引脚拉低
    // 此处假设模块正在运行，拉低一段时间以模拟触发学习
    GPIO_ClearOutBits(PROXIMITY_IN_GPIO_PORT, PROXIMITY_IN_GPIO_PIN);
    Delay_ms(200); // 拉低 200ms
    GPIO_SetOutBits(PROXIMITY_IN_GPIO_PORT, PROXIMITY_IN_GPIO_PIN);
}
