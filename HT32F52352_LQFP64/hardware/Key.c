#include "Key.h"
#include "BFTM0.h"

/* 延时函数 (ms) */
static void Delay_ms(uint32_t ms)
{
    uint32_t start = bftm0_ct;
    while((bftm0_ct - start) < ms);
}

/* 初始化按键引脚 */
void Key_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
    CKCUClock.Bit.PD = 1;
    CKCUClock.Bit.PB = 1;
    CKCUClock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    /* 配置 Key1-PD1, Key2-PD2, Key3-PD3 */
    AFIO_GPxConfig(GPIO_PD, AFIO_PIN_1, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PD, AFIO_PIN_2, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PD, AFIO_PIN_3, AFIO_MODE_1);
    
    GPIO_DirectionConfig(HT_GPIOD, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_DIR_IN);
    GPIO_InputConfig(HT_GPIOD, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, ENABLE);
    GPIO_PullResistorConfig(HT_GPIOD, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_PR_UP); // 开启上拉

    /* 配置 Key4-PB6 */
    AFIO_GPxConfig(GPIO_PB, AFIO_PIN_6, AFIO_MODE_1);
    GPIO_DirectionConfig(HT_GPIOB, GPIO_PIN_6, GPIO_DIR_IN);
    GPIO_InputConfig(HT_GPIOB, GPIO_PIN_6, ENABLE);
    GPIO_PullResistorConfig(HT_GPIOB, GPIO_PIN_6, GPIO_PR_UP); // 开启上拉
}

/* 获取按键编号 (带消抖和松手检测) */
KEY_Enum Key_GetNum(void)
{
    KEY_Enum KeyNum = KEY_NONE;

    /* 检测按下 (低电平触发) */
    if (GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_1) == RESET) KeyNum = KEY1;
    else if (GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_2) == RESET) KeyNum = KEY2;
    else if (GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_3) == RESET) KeyNum = KEY3;
    else if (GPIO_ReadInBit(HT_GPIOB, GPIO_PIN_6) == RESET) KeyNum = KEY4;

    if (KeyNum != KEY_NONE)
    {
        Delay_ms(20); // 消抖
        
        // 再次确认按下
        if (KeyNum == KEY1 && GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_1) == RESET);
        else if (KeyNum == KEY2 && GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_2) == RESET);
        else if (KeyNum == KEY3 && GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_3) == RESET);
        else if (KeyNum == KEY4 && GPIO_ReadInBit(HT_GPIOB, GPIO_PIN_6) == RESET);
        else return KEY_NONE;

        // 等待松手 (阻塞式，为了逻辑简单)
        if (KeyNum == KEY1) while(GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_1) == RESET);
        else if (KeyNum == KEY2) while(GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_2) == RESET);
        else if (KeyNum == KEY3) while(GPIO_ReadInBit(HT_GPIOD, GPIO_PIN_3) == RESET);
        else if (KeyNum == KEY4) while(GPIO_ReadInBit(HT_GPIOB, GPIO_PIN_6) == RESET);
        
        Delay_ms(20); // 松手消抖
    }

    return KeyNum;
}
