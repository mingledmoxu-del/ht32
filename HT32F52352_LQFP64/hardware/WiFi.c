#include "WiFi.h"
#include "OLED.h"
#include "BFTM0.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

#define RX_BUF_SIZE 1024
static uint8_t rx_buf[RX_BUF_SIZE];
static uint16_t rx_ptr = 0;
static uint8_t g_in_wifi_update = 0; 

extern int g_feed_hour;
extern uint8_t g_feed_hour_changed;
extern uint8_t g_cloud_motor_trigger;

void USART0_Configuration(void)
{
  CKCU_PeripClockConfig_TypeDef CKCUClock = {{ 0 }};
  USART_InitTypeDef USART_InitStructure;
  CKCUClock.Bit.AFIO = 1; CKCUClock.Bit.PA = 1; CKCUClock.Bit.USART0 = 1;
  CKCU_PeripClockConfig(CKCUClock, ENABLE);
  AFIO_GPxConfig(GPIO_PA, AFIO_PIN_8, AFIO_FUN_USART_UART);
  AFIO_GPxConfig(GPIO_PA, AFIO_PIN_10, AFIO_FUN_USART_UART);
  USART_InitStructure.USART_BaudRate = 115200;
  USART_InitStructure.USART_WordLength = USART_WORDLENGTH_8B;
  USART_InitStructure.USART_StopBits = USART_STOPBITS_1;
  USART_InitStructure.USART_Parity = USART_PARITY_NO;
  USART_InitStructure.USART_Mode = USART_MODE_NORMAL;
  USART_Init(HT_USART0, &USART_InitStructure);
  USART_IntConfig(HT_USART0, USART_INT_RXDR, ENABLE);
  NVIC_EnableIRQ(USART0_IRQn);
  USART_TxCmd(HT_USART0, ENABLE);
  USART_RxCmd(HT_USART0, ENABLE);
}

void USART0_IRQHandler(void) {
  if (USART_GetFlagStatus(HT_USART0, USART_FLAG_RXDR)) {
    uint8_t data = USART_ReceiveData(HT_USART0);
    if (rx_ptr < RX_BUF_SIZE - 1) { rx_buf[rx_ptr++] = data; rx_buf[rx_ptr] = '\0'; }
    else rx_ptr = 0;
  }
}

void WiFi_ClearBuf(void) { memset(rx_buf, 0, RX_BUF_SIZE); rx_ptr = 0; }

void WiFi_SendString(char *str) {
  while (*str) {
    while (USART_GetFlagStatus(HT_USART0, USART_FLAG_TXC) == RESET);
    USART_SendData(HT_USART0, *str++);
  }
}

void WiFi_SendPrintf(const char *fmt, ...) {
  char buf[256]; va_list ap; va_start(ap, fmt); vsprintf(buf, fmt, ap); va_end(ap);
  WiFi_SendString(buf);
}

// 带有偏移量的搜索，只查找新产生的数据
uint8_t WiFi_WaitResponseOffset(char *expect, uint32_t timeout_ms, uint16_t start_offset) {
  uint32_t start_tick = bftm0_ct;
  while ((bftm0_ct - start_tick) < timeout_ms) {
    if (rx_ptr > start_offset) {
      if (strstr((char *)(rx_buf + start_offset), expect)) return 1;
    }
    if (strstr((char *)(rx_buf + start_offset), "ERROR")) return 0;
  }
  return 0;
}

uint8_t WiFi_WaitResponse(char *expect, uint32_t timeout_ms) {
  return WiFi_WaitResponseOffset(expect, timeout_ms, 0);
}

void WiFi_Init(void) { USART0_Configuration(); WiFi_ClearBuf(); }

uint8_t WiFi_Connect(uint8_t silent)
{
  uint8_t retry = 0;
  WiFi_ClearBuf(); 
  WiFi_SendString("AT+RST\r\n"); 
  bftm0_delay(3000); 
  WiFi_SendString("AT+CWMODE=1\r\n"); 
  WiFi_WaitResponse("OK", 1000);

  for (retry = 0; retry < 3; retry++) {
      WiFi_ClearBuf();
      WiFi_SendPrintf("AT+CWJAP=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PASS);
      if (WiFi_WaitResponse("WIFI GOT IP", 15000)) break;
      bftm0_delay(2000);
  }
  if (retry == 3) return 0;

  WiFi_ClearBuf(); 
  WiFi_SendString("AT+MQTTCLEAN=0\r\n"); 
  bftm0_delay(500);

  WiFi_ClearBuf();
  WiFi_SendPrintf("AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"", ONENET_DEVID, ONENET_PROID);
  WiFi_SendString(ONENET_TOKEN);
  WiFi_SendString("\",0,0,\"\"\r\n");
  if (!WiFi_WaitResponse("OK", 3000)) return 0;

  WiFi_ClearBuf();
  WiFi_SendPrintf("AT+MQTTCONN=0,\"%s\",%d,1\r\n", ONENET_HOST, ONENET_PORT);
  if (!WiFi_WaitResponse("+MQTTCONNECTED", 10000)) return 0;

  WiFi_ClearBuf();
  WiFi_SendPrintf("AT+MQTTSUB=0,\"$sys/%s/%s/thing/property/set\",1\r\n", ONENET_PROID, ONENET_DEVID);
  WiFi_WaitResponse("OK", 1000);
  return 1;
}

uint8_t WiFi_IsConnected(void) {
  WiFi_SendString("AT+MQTTCONN?\r\n");
  if (WiFi_WaitResponse("+MQTTCONN:0,4", 300)) return 1;
  return 0;
}

static uint8_t WiFi_PublishRawQoS(char *topic, char *json, uint8_t qos) {
  uint16_t len = strlen(json);
  
  if (strstr(topic, "set_reply") == NULL) {
    WiFi_Update(); 
  }
  
  uint16_t mark = rx_ptr; 
  WiFi_SendPrintf("AT+MQTTPUBRAW=0,\"%s\",%d,%d,0\r\n", topic, len, qos);
  
  if (WiFi_WaitResponseOffset(">", 800, mark)) {
    mark = rx_ptr;
    WiFi_SendString(json);
    if (WiFi_WaitResponseOffset("OK", 1200, mark)) return 1;
  }
  return 0;
}

uint8_t WiFi_SendData(int32_t weight, int temp, int humi, uint8_t pir, uint8_t prox, uint8_t motor) {
  char topic[128], payload[512]; 
  sprintf(topic, "$sys/%s/%s/thing/property/post", ONENET_PROID, ONENET_DEVID);
  sprintf(payload, "{\"id\":\"%d\",\"version\":\"1.0\",\"params\":{\"height\":{\"value\":%d},\"temp\":{\"value\":%d},\"humi\":{\"value\":%d},\"pir\":{\"value\":%s},\"prox\":{\"value\":%s},\"motor_flag\":{\"value\":%s},\"feed_hour\":{\"value\":%d}}}",
          (int)(bftm0_ct % 1000), (int)(weight/10), temp, humi, pir ? "true" : "false", prox ? "true" : "false", motor ? "true" : "false", g_feed_hour);
  return WiFi_PublishRawQoS(topic, payload, 0);
}

void WiFi_SendRecord(char *record) {
  char topic[128], json[128];
  sprintf(topic, "$sys/%s/%s/thing/property/post", ONENET_PROID, ONENET_DEVID);
  sprintf(json, "{\"id\":\"%d\",\"version\":\"1.0\",\"params\":{\"record\":{\"value\":\"%s\"}}}", (int)(bftm0_ct % 1000), record);
  WiFi_PublishRawQoS(topic, json, 0);
}

void WiFi_SendReply(char *id_raw, int code) {
  char topic[128], json[256];
  sprintf(topic, "$sys/%s/%s/thing/property/set_reply", ONENET_PROID, ONENET_DEVID);
  sprintf(json, "{\"id\":\"%s\",\"code\":%d,\"msg\":\"success\",\"version\":\"1.0\"}", id_raw, code);
  
  uint16_t len = strlen(json);
  uint16_t mark = rx_ptr;
  WiFi_SendPrintf("AT+MQTTPUBRAW=0,\"%s\",%d,%d,0\r\n", topic, len, 0);
  if (WiFi_WaitResponseOffset(">", 500, mark)) {
    WiFi_SendString(json);
    WiFi_WaitResponseOffset("OK", 800, rx_ptr);
  }
}

uint8_t WiFi_Update(void) {
  if (g_in_wifi_update || rx_ptr < 10) return 0;
  g_in_wifi_update = 1;

  char *p_buf = (char *)rx_buf;
  char *p_recv = strstr(p_buf, "+MQTTSUBRECV:");
  if (!p_recv) {
    if (rx_ptr > 900) WiFi_ClearBuf();
    g_in_wifi_update = 0;
    return 0;
  }

  char *p_motor = strstr(p_recv, "\"motor_flag\"");
  char *p_feed = strstr(p_recv, "\"feed_hour\"");
  uint8_t handled = 0;
  char id_str[64] = {0};
  
  if (p_motor || p_feed) {
    char *p_id_search = strstr(p_recv, "\"id\"");
    if (p_id_search) {
      char *p_colon = strchr(p_id_search, ':');
      if (p_colon) {
        char *p_v = p_colon + 1;
        while (*p_v == ' ' || *p_v == '\"') p_v++;
        char *p_end = strpbrk(p_v, "\",}");
        if (p_end) {
          int len = p_end - p_v;
          if (len > 0 && len < 63) { strncpy(id_str, p_v, len); id_str[len] = '\0'; }
        }
      }
    }

    if (p_motor) {
      char *p_val = strstr(p_motor, "\"value\":");
      if (p_val && (p_val - p_motor < 64)) {
        if (strstr(p_val, "true") || strstr(p_val, "1")) { g_cloud_motor_trigger = 1; handled = 1; }
      } else {
        char *p_colon = strchr(p_motor, ':');
        if (p_colon && (p_colon - p_motor < 32)) {
          char *p_next = p_colon + 1;
          while (*p_next == ' ' || *p_next == '\"') p_next++;
          if (strncmp(p_next, "true", 4) == 0 || *p_next == '1') { g_cloud_motor_trigger = 1; handled = 1; }
        }
      }
    }

    if (p_feed) {
      char *p_val = strstr(p_feed, "\"value\":");
      char *p_num = NULL;
      if (p_val && (p_val - p_feed < 64)) p_num = p_val + 8;
      else {
        char *p_colon = strchr(p_feed, ':');
        if (p_colon && (p_colon - p_feed < 32)) p_num = p_colon + 1;
      }
      if (p_num) {
        while (*p_num == ' ' || *p_num == '\"') p_num++;
        int hour = atoi(p_num);
        if (hour >= 0 && hour <= 23) {
          if (g_feed_hour != hour) { g_feed_hour = hour; g_feed_hour_changed = 1; }
          handled = 1;
        }
      }
    }

    if (id_str[0] != '\0') {
      WiFi_SendReply(id_str, 200);
    }
    WiFi_ClearBuf();
  } else {
    if (rx_ptr > 500) WiFi_ClearBuf();
  }

  g_in_wifi_update = 0;
  return handled;
}
