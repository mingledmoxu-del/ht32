#ifndef __DHT11_H
#define __DHT11_H

#include "ht32.h"

#define DHT11_GPIO_PORT       HT_GPIOA
#define DHT11_GPIO_PIN        GPIO_PIN_7

/* 11: DHT11, 22: DHT22/AM2302 */
#ifndef DHT_SENSOR_TYPE
#define DHT_SENSOR_TYPE       11
#endif

typedef struct
{
    uint8_t temp;
    uint8_t humi;
} DHT11_Data_Typedef;

#define DHT11_ERR_NONE          0U
#define DHT11_ERR_POWER_WAIT    1U
#define DHT11_ERR_NO_RESPONSE   2U
#define DHT11_ERR_BIT_TIMEOUT   3U
#define DHT11_ERR_CHECKSUM      4U

extern volatile uint8_t g_dht11_last_error;
extern volatile uint8_t g_dht11_last_frame[5];

uint8_t DHT11_Init(void);
uint8_t DHT11_Read_Data(DHT11_Data_Typedef *DHT11_Data);

#endif
