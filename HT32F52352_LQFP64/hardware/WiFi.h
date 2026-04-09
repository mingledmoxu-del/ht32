#ifndef __WIFI_H
#define __WIFI_H

#include "ht32.h"

/* WiFi 配置 */
#define WIFI_SSID       "test"
#define WIFI_PASS       "87654321"

/* OneNET 配置 */
#define ONENET_HOST     "mqtts.heclouds.com"
#define ONENET_PORT     1883
#define ONENET_DEVID    "pet"
#define ONENET_PROID    "cRYuMEVk34"
#define ONENET_TOKEN    "version=2018-10-31&res=products%2FcRYuMEVk34%2Fdevices%2Fpet&et=1972441318&method=md5&sign=5Ke6GX%2B21eZ%2Fl0sglVBl2A%3D%3D"

/* 函数声明 */
void WiFi_Init(void);
uint8_t WiFi_Connect(uint8_t silent);
uint8_t WiFi_IsConnected(void);
uint8_t WiFi_SendData(int32_t weight, int temp, int humi, uint8_t pir, uint8_t prox, uint8_t motor);
void WiFi_SendRecord(char *record);
uint8_t WiFi_Update(void);

#endif
