#include "Weight.h"
#include <string.h>

#define FILTER_SIZE 4

/* 私有变量 */
static volatile int32_t g_raw_weight_dg = 0;   // 模块返回的原始值
static volatile int32_t g_weight_offset = 0;   // 软件零点偏移
static volatile uint8_t g_has_new_weight = 0;
static volatile uint32_t g_rx_byte_count = 0;
static volatile uint32_t g_weight_frame_count = 0;

/* 滤波器相关 */
static int32_t g_filter_buf[FILTER_SIZE];
static uint8_t g_filter_index = 0;
static int32_t g_filtered_weight = 0;

static uint8_t g_rx_frame[8];
static uint8_t g_rx_index = 0;
static uint8_t g_display_buffer[8]; 

/* 校验和计算 */
static uint8_t Weight_Checksum(const uint8_t *frame)
{
    uint16_t sum = 0;
    sum += frame[2];
    sum += frame[3];
    sum += frame[4];
    sum += frame[5];
    sum += frame[6];
    return (uint8_t)(sum & 0xFF);
}

void Weight_Init(void)
{
    CKCU_PeripClockConfig_TypeDef CKCUClock = {{0}};
    USART_InitTypeDef USART_InitStructure;

    CKCUClock.Bit.AFIO   = 1;
    CKCUClock.Bit.PA     = 1;
    CKCUClock.Bit.USART1 = 1;
    CKCU_PeripClockConfig(CKCUClock, ENABLE);

    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_4, AFIO_MODE_6);
    AFIO_GPxConfig(GPIO_PA, AFIO_PIN_5, AFIO_MODE_6);

    GPIO_DirectionConfig(HT_GPIOA, GPIO_PIN_4, GPIO_DIR_OUT);
    GPIO_DirectionConfig(HT_GPIOA, GPIO_PIN_5, GPIO_DIR_IN);
    GPIO_InputConfig(HT_GPIOA, GPIO_PIN_5, ENABLE);

    USART_StructInit(&USART_InitStructure); 
    USART_InitStructure.USART_BaudRate = 9600;
    USART_InitStructure.USART_WordLength = USART_WORDLENGTH_8B;
    USART_InitStructure.USART_StopBits = USART_STOPBITS_1;
    USART_InitStructure.USART_Parity = USART_PARITY_NO;
    USART_InitStructure.USART_Mode = USART_MODE_NORMAL;
    USART_Init(HT_USART1, &USART_InitStructure);

    USART_RxCmd(HT_USART1, ENABLE);
    USART_TxCmd(HT_USART1, ENABLE);
    USART_IntConfig(HT_USART1, USART_INT_RXDR, ENABLE);
    NVIC_EnableIRQ(USART1_IRQn);
    
    g_weight_offset = 0; 
    memset(g_filter_buf, 0, sizeof(g_filter_buf));
}

void Weight_Zero(void)
{
    // 软件去皮：将当前滤波后的原始值设为偏移量
    g_weight_offset = g_filtered_weight;
    
    // 不再发送 0xFC 指令，避免与软件逻辑冲突，提高响应速度
}

uint8_t Weight_GetResult(Weight_Data_Typedef *data)
{
    /* 使用滤波后的值计算 */
    int32_t current_weight = -(g_filtered_weight - g_weight_offset);
    
    data->weight_dec = current_weight;
    data->is_ready = g_weight_frame_count; 
    data->status = g_rx_byte_count & 0xFF;  
    return g_has_new_weight;
}

void Weight_GetRaw8(uint8_t *buf)
{
    memcpy(buf, g_display_buffer, 8);
}

void USART1_IRQHandler(void)
{
    uint8_t ch;

    if (USART_GetFlagStatus(HT_USART1, USART_FLAG_RXDR))
    {
        ch = (uint8_t)USART_ReceiveData(HT_USART1);
        g_rx_byte_count++;

        for(uint8_t i=0; i<7; i++) g_display_buffer[i] = g_display_buffer[i+1];
        g_display_buffer[7] = ch;

        if (g_rx_index == 0)
        {
            if (ch == 0xAC || ch == 0xFC) g_rx_frame[g_rx_index++] = ch;
        }
        else if (g_rx_index == 1)
        {
            if (ch == 0x05) g_rx_frame[g_rx_index++] = ch;
            else g_rx_index = 0;
        }
        else
        {
            g_rx_frame[g_rx_index++] = ch;
            if (g_rx_index >= 8)
            {
                if (g_rx_frame[7] == Weight_Checksum(g_rx_frame))
                {
                    if (g_rx_frame[0] == 0xAC)
                    {
                        uint32_t raw = ((uint32_t)g_rx_frame[2] << 16) | ((uint32_t)g_rx_frame[3] << 8) | (uint32_t)g_rx_frame[4];
                        int32_t val = (int32_t)raw;
                        if (g_rx_frame[5] != 0) val = -val;
                        
                        g_raw_weight_dg = val;
                        
                        /* 1. 更新滤波窗口 */
                        g_filter_buf[g_filter_index] = val;
                        g_filter_index = (g_filter_index + 1) % FILTER_SIZE;
                        
                        /* 2. 计算平均值 */
                        int64_t sum = 0;
                        for(uint8_t i=0; i<FILTER_SIZE; i++) sum += g_filter_buf[i];
                        g_filtered_weight = (int32_t)(sum / FILTER_SIZE);
                        
                        /* 上电预热：跳过前 15 帧（滤波窗口填满），取第 16 帧作为零点 */
                        static uint8_t warmup_count = 0;
                        if(warmup_count < 16) {
                            warmup_count++;
                            if(warmup_count == 16) {
                                g_weight_offset = g_filtered_weight;
                            }
                        }
                        
                        g_has_new_weight = 1;
                    }
                    g_weight_frame_count++;
                }
                g_rx_index = 0;
            }
        }
    }
}
