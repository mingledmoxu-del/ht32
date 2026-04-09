#include "DS1302.h"

#define DS1302_REG_SECONDS     0x80U
#define DS1302_REG_MINUTES     0x82U
#define DS1302_REG_HOURS       0x84U
#define DS1302_REG_DATE        0x86U
#define DS1302_REG_MONTH       0x88U
#define DS1302_REG_DAY         0x8AU
#define DS1302_REG_YEAR        0x8CU
#define DS1302_REG_WP          0x8EU

#define DS1302_CH_BIT          0x80U
#define DS1302_HOUR_12H_BIT    0x80U
#define DS1302_HOUR_PM_BIT     0x20U
#define DS1302_WP_BIT          0x80U

#define DS1302_IO_DELAY_US     2U

#define DS1302_CLK_H()         GPIO_SetOutBits(DS1302_CLK_GPIO_PORT, DS1302_CLK_GPIO_PIN)
#define DS1302_CLK_L()         GPIO_ClearOutBits(DS1302_CLK_GPIO_PORT, DS1302_CLK_GPIO_PIN)
#define DS1302_RST_H()         GPIO_SetOutBits(DS1302_RST_GPIO_PORT, DS1302_RST_GPIO_PIN)
#define DS1302_RST_L()         GPIO_ClearOutBits(DS1302_RST_GPIO_PORT, DS1302_RST_GPIO_PIN)
#define DS1302_DAT_H()         GPIO_SetOutBits(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN)
#define DS1302_DAT_L()         GPIO_ClearOutBits(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN)
#define DS1302_DAT_R()         ((uint8_t)GPIO_ReadInBit(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN))

static void DS1302_DelayUs(uint32_t us)
{
    volatile uint32_t loops;
    uint32_t cycles_per_us = SystemCoreClock / 3000000U;

    if (cycles_per_us == 0U)
    {
        cycles_per_us = 1U;
    }

    while (us-- > 0U)
    {
        for (loops = cycles_per_us; loops > 0U; --loops)
        {
            __NOP();
        }
    }
}

static void DS1302_DataOut(void)
{
    GPIO_DirectionConfig(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN, GPIO_DIR_OUT);
}

static void DS1302_DataIn(void)
{
    GPIO_DirectionConfig(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN, GPIO_DIR_IN);
    GPIO_InputConfig(DS1302_DAT_GPIO_PORT, DS1302_DAT_GPIO_PIN, ENABLE);
}

static uint8_t DS1302_BcdToDec(uint8_t bcd)
{
    return (uint8_t)(((bcd >> 4) * 10U) + (bcd & 0x0FU));
}

static uint8_t DS1302_DecToBcd(uint8_t dec)
{
    return (uint8_t)(((dec / 10U) << 4) | (dec % 10U));
}

static void DS1302_BeginTransfer(void)
{
    DS1302_RST_L();
    DS1302_CLK_L();
    DS1302_DelayUs(DS1302_IO_DELAY_US);
    DS1302_RST_H();
    DS1302_DelayUs(DS1302_IO_DELAY_US);
}

static void DS1302_EndTransfer(void)
{
    DS1302_RST_L();
    DS1302_DelayUs(DS1302_IO_DELAY_US);
    DS1302_CLK_L();
    DS1302_DataOut();
    DS1302_DAT_H();
}

static void DS1302_WriteRawByte(uint8_t data)
{
    uint8_t i;

    DS1302_DataOut();
    for (i = 0U; i < 8U; ++i)
    {
        DS1302_CLK_L();
        if ((data & 0x01U) != 0U)
        {
            DS1302_DAT_H();
        }
        else
        {
            DS1302_DAT_L();
        }
        DS1302_DelayUs(DS1302_IO_DELAY_US);
        DS1302_CLK_H();
        DS1302_DelayUs(DS1302_IO_DELAY_US);
        data >>= 1;
    }

    DS1302_CLK_L();
}

static uint8_t DS1302_ReadRawByte(void)
{
    uint8_t i;
    uint8_t data = 0U;

    DS1302_DataIn();
    DS1302_DelayUs(DS1302_IO_DELAY_US); // 切换方向后稍作延迟

    for (i = 0U; i < 8U; ++i)
    {
        // 数据在 CLK 变低后由 DS1302 置于总线上，因此在拉高前读取
        if (DS1302_DAT_R() != 0U)
        {
            data |= (uint8_t)(1U << i);
        }
        
        DS1302_CLK_H();
        DS1302_DelayUs(DS1302_IO_DELAY_US);
        DS1302_CLK_L();
        DS1302_DelayUs(DS1302_IO_DELAY_US);
    }

    return data;
}

static uint8_t DS1302_ReadRegisterRaw(uint8_t addr)
{
    uint8_t data;

    DS1302_BeginTransfer();
    DS1302_WriteRawByte((uint8_t)(addr | 0x01U));
    data = DS1302_ReadRawByte();
    DS1302_EndTransfer();

    return data;
}

static uint8_t DS1302_ReadHour24(void)
{
    uint8_t raw = DS1302_ReadRegisterRaw(DS1302_REG_HOURS);

    if ((raw & DS1302_HOUR_12H_BIT) != 0U)
    {
        uint8_t hour = DS1302_BcdToDec((uint8_t)(raw & 0x1FU));
        if ((raw & DS1302_HOUR_PM_BIT) != 0U)
        {
            if (hour < 12U)
            {
                hour = (uint8_t)(hour + 12U);
            }
        }
        else if (hour == 12U)
        {
            hour = 0U;
        }
        return hour;
    }

    return DS1302_BcdToDec((uint8_t)(raw & 0x3FU));
}

static uint8_t DS1302_IsTimeValid(const DS1302_Time_Typedef *time)
{
    if (time->year < 2000U || time->year > 2099U) return 0U;
    if (time->month < 1U || time->month > 12U) return 0U;
    if (time->date < 1U || time->date > 31U) return 0U;
    if (time->hour > 23U) return 0U;
    if (time->minute > 59U) return 0U;
    if (time->second > 59U) return 0U;
    if (time->day < 1U || time->day > 7U) return 0U;
    return 1U;
}

void DS1302_WriteByte(uint8_t addr, uint8_t dat)
{
    DS1302_BeginTransfer();
    DS1302_WriteRawByte((uint8_t)(addr & 0xFEU));
    DS1302_WriteRawByte(dat);
    DS1302_EndTransfer();
}

uint8_t DS1302_ReadByte(uint8_t addr)
{
    return DS1302_ReadRegisterRaw((uint8_t)(addr & 0xFEU));
}

void DS1302_Init(void)
{
    CKCU_PeripClockConfig_TypeDef clock = {{0}};

    clock.Bit.PA = 1;
    clock.Bit.PC = 1;
    clock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(clock, ENABLE);

    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_4, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PC, AFIO_PIN_5, AFIO_MODE_1);
    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_6, AFIO_MODE_1);

    GPIO_DirectionConfig(DS1302_CLK_GPIO_PORT, DS1302_CLK_GPIO_PIN, GPIO_DIR_OUT);
    GPIO_DirectionConfig(DS1302_RST_GPIO_PORT, DS1302_RST_GPIO_PIN, GPIO_DIR_OUT);
    DS1302_DataOut();

    DS1302_RST_L();
    DS1302_CLK_L();
    DS1302_DAT_H();

    DS1302_WriteByte(DS1302_REG_WP, 0x00U);
    // 显式清除秒寄存器的 CH 位以启动时钟
    uint8_t current_sec = DS1302_ReadByte(DS1302_REG_SECONDS);
    DS1302_WriteByte(DS1302_REG_SECONDS, current_sec & 0x7FU);
}

void DS1302_SetTime(DS1302_Time_Typedef *time)
{
    if (time == 0)
    {
        return;
    }

    DS1302_WriteByte(DS1302_REG_WP, 0x00U);
    DS1302_WriteByte(DS1302_REG_SECONDS, DS1302_DecToBcd((uint8_t)(time->second % 60U)));
    DS1302_WriteByte(DS1302_REG_MINUTES, DS1302_DecToBcd((uint8_t)(time->minute % 60U)));
    DS1302_WriteByte(DS1302_REG_HOURS, DS1302_DecToBcd((uint8_t)(time->hour % 24U)));
    DS1302_WriteByte(DS1302_REG_DATE, DS1302_DecToBcd(time->date));
    DS1302_WriteByte(DS1302_REG_MONTH, DS1302_DecToBcd(time->month));
    DS1302_WriteByte(DS1302_REG_DAY, DS1302_DecToBcd(time->day));
    DS1302_WriteByte(DS1302_REG_YEAR, DS1302_DecToBcd((uint8_t)(time->year % 100U)));
    DS1302_WriteByte(DS1302_REG_WP, DS1302_WP_BIT);
}

void DS1302_GetTime(DS1302_Time_Typedef *time)
{
    DS1302_Time_Typedef sample_a;
    DS1302_Time_Typedef sample_b;
    uint8_t second_raw;

    if (time == 0)
    {
        return;
    }

    second_raw = DS1302_ReadRegisterRaw(DS1302_REG_SECONDS);
    sample_a.second = DS1302_BcdToDec((uint8_t)(second_raw & 0x7FU));
    sample_a.minute = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_MINUTES) & 0x7FU));
    sample_a.hour   = DS1302_ReadHour24();
    sample_a.date   = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_DATE) & 0x3FU));
    sample_a.month  = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_MONTH) & 0x1FU));
    sample_a.day    = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_DAY) & 0x07U));
    sample_a.year   = (uint16_t)(2000U + DS1302_BcdToDec(DS1302_ReadRegisterRaw(DS1302_REG_YEAR)));

    second_raw = DS1302_ReadRegisterRaw(DS1302_REG_SECONDS);
    sample_b.second = DS1302_BcdToDec((uint8_t)(second_raw & 0x7FU));
    sample_b.minute = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_MINUTES) & 0x7FU));
    sample_b.hour   = DS1302_ReadHour24();
    sample_b.date   = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_DATE) & 0x3FU));
    sample_b.month  = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_MONTH) & 0x1FU));
    sample_b.day    = DS1302_BcdToDec((uint8_t)(DS1302_ReadRegisterRaw(DS1302_REG_DAY) & 0x07U));
    sample_b.year   = (uint16_t)(2000U + DS1302_BcdToDec(DS1302_ReadRegisterRaw(DS1302_REG_YEAR)));

    if (DS1302_IsTimeValid(&sample_b) != 0U)
    {
        *time = sample_b;
    }
    else if (DS1302_IsTimeValid(&sample_a) != 0U)
    {
        *time = sample_a;
    }
}
