#include "DHT11.h"
#include "BFTM0.h"

#define DHT11_START_LOW_MS          20U
#define DHT11_START_RELEASE_US      60U
#define DHT11_POWER_ON_DELAY_MS     1200U
#define DHT11_RESPONSE_TIMEOUT_US   400U
#define DHT11_BIT_TIMEOUT_US        120U
#define DHT11_BIT_HIGH_MAX_TICKS    200U
#define DHT11_BIT_HIGH_THRESHOLD    40U
#define DHT11_RETRY_COUNT           3U

static uint8_t s_dht11_initialized = 0U;
static uint32_t s_dht11_ready_tick = 0U;
volatile uint8_t g_dht11_last_error = DHT11_ERR_NONE;
volatile uint8_t g_dht11_last_frame[5] = {0};

static void DHT11_DelayUs(uint32_t us)
{
    volatile uint32_t i;

    while (us-- > 0U)
    {
        for (i = 0U; i < 20U; ++i)
        {
            __NOP();
        }
    }
}

static void DHT11_DelayMs(uint32_t ms)
{
    uint32_t start = bftm0_ct;

    while ((bftm0_ct - start) < ms)
    {
    }
}

static void DHT11_ModeOut(void)
{
    GPIO_DirectionConfig(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_DIR_OUT);
}

static void DHT11_ModeIn(void)
{
    GPIO_DirectionConfig(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_DIR_IN);
    GPIO_InputConfig(DHT11_GPIO_PORT, DHT11_GPIO_PIN, ENABLE);
}

static void DHT11_LineHigh(void)
{
    GPIO_SetOutBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

static void DHT11_LineLow(void)
{
    GPIO_ClearOutBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

static uint8_t DHT11_ReadLine(void)
{
    return (uint8_t)GPIO_ReadInBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

static uint8_t DHT11_WaitForLevel(uint8_t level, uint32_t timeout_us)
{
    while (timeout_us-- > 0U)
    {
        if (DHT11_ReadLine() == level)
        {
            return 0U;
        }
        DHT11_DelayUs(1U);
    }

    return 1U;
}

static void DHT11_ConfigPin(void)
{
    CKCU_PeripClockConfig_TypeDef clock = {{0}};

    clock.Bit.PA = 1;
    clock.Bit.AFIO = 1;
    CKCU_PeripClockConfig(clock, ENABLE);

    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_7, AFIO_MODE_1);
    GPIO_PullResistorConfig(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_PR_UP);

    DHT11_ModeOut();
    DHT11_LineHigh();
}

static void DHT11_StartSignal(void)
{
    DHT11_ModeOut();
    DHT11_LineHigh();
    DHT11_DelayUs(20U);
    DHT11_LineLow();
    DHT11_DelayMs(DHT11_START_LOW_MS);
    DHT11_LineHigh();
    DHT11_DelayUs(DHT11_START_RELEASE_US);
    DHT11_ModeIn();
    DHT11_DelayUs(10U);
}

static uint8_t DHT11_CheckResponse(void)
{
    if (DHT11_WaitForLevel(0U, DHT11_RESPONSE_TIMEOUT_US) != 0U)
    {
        return 1U;
    }

    if (DHT11_WaitForLevel(1U, DHT11_RESPONSE_TIMEOUT_US) != 0U)
    {
        return 1U;
    }

    if (DHT11_WaitForLevel(0U, DHT11_RESPONSE_TIMEOUT_US) != 0U)
    {
        return 1U;
    }

    return 0U;
}

static uint8_t DHT11_ReadBit(uint8_t *bit)
{
    uint32_t high_ticks = 0U;

    if (DHT11_WaitForLevel(1U, DHT11_BIT_TIMEOUT_US) != 0U)
    {
        return 1U;
    }

    while (DHT11_ReadLine() != 0U)
    {
        ++high_ticks;
        if (high_ticks > DHT11_BIT_HIGH_MAX_TICKS)
        {
            return 1U;
        }
    }

    *bit = (high_ticks > DHT11_BIT_HIGH_THRESHOLD) ? 1U : 0U;
    return 0U;
}

static uint8_t DHT11_ReadByte(uint8_t *value)
{
    uint8_t bit = 0U;
    uint8_t i;
    uint8_t data = 0U;

    for (i = 0U; i < 8U; ++i)
    {
        data <<= 1;
        if (DHT11_ReadBit(&bit) != 0U)
        {
            return 1U;
        }
        data |= bit;
    }

    *value = data;
    return 0U;
}

static uint8_t DHT11_ReadFrame(uint8_t frame[5])
{
    uint8_t i;
    uint32_t primask;

    DHT11_StartSignal();

    primask = __get_PRIMASK();
    __disable_irq();

    if (DHT11_CheckResponse() != 0U)
    {
        if (primask == 0U)
        {
            __enable_irq();
        }
        DHT11_ModeOut();
        DHT11_LineHigh();
        g_dht11_last_error = DHT11_ERR_NO_RESPONSE;
        return 1U;
    }

    for (i = 0U; i < 5U; ++i)
    {
        if (DHT11_ReadByte(&frame[i]) != 0U)
        {
            if (primask == 0U)
            {
                __enable_irq();
            }
            DHT11_ModeOut();
            DHT11_LineHigh();
            g_dht11_last_error = DHT11_ERR_BIT_TIMEOUT;
            return 1U;
        }
    }

    if (primask == 0U)
    {
        __enable_irq();
    }

    DHT11_ModeOut();
    DHT11_LineHigh();

    if ((uint8_t)(frame[0] + frame[1] + frame[2] + frame[3]) != frame[4])
    {
        g_dht11_last_error = DHT11_ERR_CHECKSUM;
        return 1U;
    }

    g_dht11_last_error = DHT11_ERR_NONE;
    return 0U;
}

uint8_t DHT11_Init(void)
{
    DHT11_ConfigPin();
    s_dht11_initialized = 1U;
    s_dht11_ready_tick = bftm0_ct;
    return 0U;
}

uint8_t DHT11_Read_Data(DHT11_Data_Typedef *DHT11_Data)
{
    uint8_t frame[5] = {0};
    uint8_t retry;

    if (DHT11_Data == 0)
    {
        g_dht11_last_error = DHT11_ERR_BIT_TIMEOUT;
        return 1U;
    }

    if (s_dht11_initialized == 0U)
    {
        DHT11_Init();
    }

    if ((bftm0_ct - s_dht11_ready_tick) < DHT11_POWER_ON_DELAY_MS)
    {
        g_dht11_last_error = DHT11_ERR_POWER_WAIT;
        return 1U;
    }

    for (retry = 0U; retry < DHT11_RETRY_COUNT; ++retry)
    {
        if (DHT11_ReadFrame(frame) == 0U)
        {
            uint16_t hum_raw;
            uint16_t temp_raw;
            g_dht11_last_frame[0] = frame[0];
            g_dht11_last_frame[1] = frame[1];
            g_dht11_last_frame[2] = frame[2];
            g_dht11_last_frame[3] = frame[3];
            g_dht11_last_frame[4] = frame[4];
#if (DHT_SENSOR_TYPE == 22)
            hum_raw = (uint16_t)(((uint16_t)frame[0] << 8) | frame[1]);
            temp_raw = (uint16_t)(((uint16_t)(frame[2] & 0x7FU) << 8) | frame[3]);
            DHT11_Data->humi = (uint8_t)((hum_raw + 5U) / 10U);
            if ((frame[2] & 0x80U) != 0U)
            {
                DHT11_Data->temp = 0U;
            }
            else
            {
                DHT11_Data->temp = (uint8_t)((temp_raw + 5U) / 10U);
            }
#else
            DHT11_Data->humi = frame[0];
            DHT11_Data->temp = frame[2];
#endif
            return 0U;
        }

        DHT11_DelayMs(5U);
    }

    if (g_dht11_last_error == DHT11_ERR_NONE)
    {
        g_dht11_last_error = DHT11_ERR_NO_RESPONSE;
    }
    return 1U;
}
