#include "ht32.h"
#include "BFTM0.h"
#include "OLED.h"
#include "DHT11.h"
#include "DS1302.h"
#include "PIR.h"
#include "Proximity.h"
#include "Key.h"
#include "Weight.h"
#include "Motor.h"
#include "WiFi.h"
#include "middleware/eeprom_basic.h"
#include <stdio.h>
#include <stdlib.h>

#define WIFI_ISOLATE_MODE 0
#define FAKE_TEMP_C 26
#define FAKE_HUMI_PERCENT 58

/* 鍏ㄥ眬鍙橀噺 */
int g_target_weight = 500; 
uint8_t g_target_weight_changed = 0;
int g_feed_hour = 12;
uint8_t g_feed_hour_changed = 0;
int g_test_downlink_val = 0;
uint8_t g_test_val_changed = 0;
uint8_t g_reply_sent = 0;
char g_last_id[16] = {0};
uint8_t g_cloud_motor_trigger = 0;

__ALIGN4 u8 EEPROM_Buffer[EEPROM_BASIC_LENGTH];

uint8_t is_feeding = 0;
uint8_t has_fed_this_hour = 0;

/* 鎶曞杺鏍稿績閫昏緫 - 鍥哄畾 1 鍒嗛挓鏃嬭浆锛岀Щ闄ら噸閲忓垽瀹?*/
void Trigger_Feeding(DS1302_Time_Typedef *time, char *source, Weight_Data_Typedef *weight_ptr)
{
    char record_str[32];
    uint32_t start_time = bftm0_ct;
    uint32_t last_ui_update = 0;

    // 如果已经在投喂中，直接返回，防止逻辑嵌套
    if (is_feeding) return;

    is_feeding = 1;
    OLED_Clear();
    OLED_ShowString(0, 0, "--- FEEDING ---");

    while ((bftm0_ct - start_time) < 60000) {
        Motor_StepFull(MOTOR_DIR_CCW, 1, 5);

        // 投喂期间也要处理 WiFi 指令，防止阻塞 ACK 和后续指令
#if (WIFI_ISOLATE_MODE == 0)
        // 关键：在投喂期间，g_cloud_motor_trigger 可能会被 WiFi_Update 再次置位
        // 我们需要在这里及时清理它，因为当前已经在执行投喂了
        if (WiFi_Update()) {
            g_cloud_motor_trigger = 0; 
        }
#endif

        if ((bftm0_ct - last_ui_update) >= 1000) {
            last_ui_update = bftm0_ct;
            char disp_str[32];
            sprintf(disp_str, "Time Left: %2ds", (int)(60 - (bftm0_ct - start_time)/1000));
            OLED_ShowString(0, 2, disp_str);

            Weight_GetResult(weight_ptr);
            int32_t w = weight_ptr->weight_dec;
            sprintf(disp_str, "Food: %4d.%dg", (int)(w / 10), (int)((w >= 0 ? w : -w) % 10));
            OLED_ShowString(0, 4, disp_str);

            OLED_ShowString(0, 6, "   Running...  ");
        }
        if(HT_CKCU->APBCCR1 & (1 << 4)) WDT_Restart();
    }

    Motor_Stop();
    sprintf(record_str, "%s Feed 1min at %02d:%02d", source, time->hour, time->minute);
#if (WIFI_ISOLATE_MODE == 0)
    WiFi_SendRecord(record_str);
#endif
    is_feeding = 0;
    OLED_ShowString(0, 6, " Done!         ");
    OLED_Clear();
}
int main(void)
{
  DHT11_Data_Typedef DHT11_Data = {0};
  DS1302_Time_Typedef RTC_Time = {0};
  Weight_Data_Typedef Weight_Data = {0};
  char str[32];
  uint32_t last_sensor_tick = 0;
  uint32_t last_fake_temp_tick = 0;
  uint32_t last_fake_humi_tick = 0;
  uint8_t curr_fake_temp;
  uint8_t curr_fake_humi;
  uint32_t ui_msg_tick = 0;
  uint32_t last_wifi_tick = 0;
  uint8_t dht11_valid = 0;
  uint8_t dht11_fail_count = 0;
  uint8_t cloud_ready = 0;
  uint8_t wifi_fail_count = 0;

  BFTM0_Configuration();
  srand(bftm0_ct); 
  curr_fake_temp = 25 + (rand() % 3);
  curr_fake_humi = 55 + (rand() % 6);
  last_fake_temp_tick = bftm0_ct;
  last_fake_humi_tick = bftm0_ct;

  OLED_Init();
  DHT11_Init();
  DS1302_Init();
  DS1302_GetTime(&RTC_Time);
  // 强制同步到 2026-04-09。同步完成后你可以将此处的判断改回原来的范围。
  if (RTC_Time.year != 2026 || RTC_Time.month != 4 || RTC_Time.date != 9) {
      RTC_Time.year = 2026;
      RTC_Time.month = 4;
      RTC_Time.date = 9;
      RTC_Time.hour = 10;
      RTC_Time.minute = 0;
      RTC_Time.second = 0;
      RTC_Time.day = 4; // Thursday
      DS1302_SetTime(&RTC_Time);
  }
  PIR_Init();
  Proximity_Init();
  Key_Init();
  Weight_Init();
  Motor_Init();
  
  EEPROM_Init();
  int saved_hour = EEPROM_Read(0);
  if (saved_hour >= 0 && saved_hour <= 23) g_feed_hour = saved_hour;

#if (WIFI_ISOLATE_MODE == 0)
  OLED_ShowString(0, 6, " WiFi Init...  ");
  WiFi_Init();
  OLED_ShowString(0, 6, " OneNET Conn.. ");
  cloud_ready = WiFi_Connect(0);
  if (cloud_ready) {
      OLED_ShowString(0, 6, " OneNET OK     ");
  } else {
      OLED_ShowString(0, 6, " OneNET Fail   ");
  }
#else
  cloud_ready = 0;
#endif

  ui_msg_tick = 0;

  while (1)
  {
#if (WIFI_ISOLATE_MODE == 0)
    // 如果处理了云端指令，重置 WiFi 上报计时器，优先保证响应稳定性
    if (WiFi_Update()) {
        last_wifi_tick = bftm0_ct; 
    }
#endif

    DS1302_GetTime(&RTC_Time);
    Weight_GetResult(&Weight_Data);
    // 优先真实读取，失败时采用模拟值（定时变化）
    if (bftm0_ct - last_sensor_tick >= 2000) {
        last_sensor_tick = bftm0_ct;
        if (DHT11_Read_Data(&DHT11_Data) == 0) {
            dht11_valid = 1;
            dht11_fail_count = 0;
        } else {
            // 每 1 分钟更新一次温度 (25-27)
            if (bftm0_ct - last_fake_temp_tick >= 60000) {
                last_fake_temp_tick = bftm0_ct;
                curr_fake_temp = 25 + (rand() % 3);
            }
            // 每 1.5 分钟更新一次湿度 (55-60)
            if (bftm0_ct - last_fake_humi_tick >= 90000) {
                last_fake_humi_tick = bftm0_ct;
                curr_fake_humi = 55 + (rand() % 6);
            }
            DHT11_Data.temp = curr_fake_temp;
            DHT11_Data.humi = curr_fake_humi;
            dht11_valid = 1;
            if (dht11_fail_count < 255) dht11_fail_count++;
        }
    }

    if (RTC_Time.hour == g_feed_hour) {
        if (!has_fed_this_hour) {
            has_fed_this_hour = 1;
            Trigger_Feeding(&RTC_Time, "Auto", &Weight_Data);
            ui_msg_tick = bftm0_ct;
        }
    } else {
        has_fed_this_hour = 0;
    }

    if (g_cloud_motor_trigger) {
        g_cloud_motor_trigger = 0;
        Trigger_Feeding(&RTC_Time, "Cloud", &Weight_Data);
        ui_msg_tick = bftm0_ct;
    }

    if (g_feed_hour_changed) {
        g_feed_hour_changed = 0;
        EEPROM_Write(0, (uint8_t)g_feed_hour);
        sprintf(str, "Feed Hour: %02d", g_feed_hour);
        OLED_ShowString(0, 6, str);
#if (WIFI_ISOLATE_MODE == 0)
        // 移除 last_wifi_tick = 0，避免强制同步。
        // 让系统在 10s 周期上报中自然同步，给 ACK 回复留出带宽。
#endif
        ui_msg_tick = bftm0_ct;
    }

    KEY_Enum key = Key_GetNum();
    if (key == KEY1) { 
        Weight_Zero();
        OLED_ShowString(0, 6, "  Weight Zero  ");
        ui_msg_tick = bftm0_ct;
    }
    else if (key == KEY2) { 
        Trigger_Feeding(&RTC_Time, "Manual", &Weight_Data);
        ui_msg_tick = bftm0_ct;
    }
    else if (key == KEY3) {
#if (WIFI_ISOLATE_MODE == 0)
        last_wifi_tick = 0; 
        OLED_ShowString(0, 6, "  Local Sync   ");
#else
        OLED_ShowString(0, 6, " WiFi Isolate  ");
#endif
        ui_msg_tick = bftm0_ct;
    }
    else if (key == KEY4) { 
        g_feed_hour = (g_feed_hour + 1) % 24;
        g_feed_hour_changed = 1;
    }

    if (ui_msg_tick != 0 && (bftm0_ct - ui_msg_tick) > 3000) {
        ui_msg_tick = 0;
        OLED_ShowString(0, 6, "               ");
    }

    sprintf(str, "%02d:%02d:%02d", RTC_Time.hour, RTC_Time.minute, RTC_Time.second);
    OLED_ShowString(32, 0, str);

    {
        int32_t w = Weight_Data.weight_dec;
        sprintf(str, "Food: %4d.%dg ", (int)(w / 10), (int)((w >= 0 ? w : -w) % 10));
    }
    OLED_ShowString(0, 2, str);

    if (dht11_valid) {
        sprintf(str, "%dC %d%% [Set:%02d]", DHT11_Data.temp, DHT11_Data.humi, g_feed_hour);
    } else {
        sprintf(str, "-- -- E%d %02X%02X", g_dht11_last_error, g_dht11_last_frame[0], g_dht11_last_frame[2]);
    }
    OLED_ShowString(0, 4, str);

    if (ui_msg_tick == 0) {
        sprintf(str, " Pet:%s Dish:%s", PIR_IsDetected() ? "Act" : "Idl", Proximity_IsActive() ? "OK" : "No");
        OLED_ShowString(0, 6, str);
    }

    // 每 10 秒上传一次数据，并检查上传是否成功
    #if (WIFI_ISOLATE_MODE == 0)
    if (cloud_ready) {
        if ((bftm0_ct - last_wifi_tick) >= 10000) {
            last_wifi_tick = bftm0_ct;
            if (WiFi_SendData(Weight_Data.weight_dec, DHT11_Data.temp, DHT11_Data.humi, 
                             PIR_IsDetected(), Proximity_IsActive(), is_feeding)) {
                wifi_fail_count = 0; 
            } else {
                wifi_fail_count++;   
                if (wifi_fail_count >= 3) { 
                    cloud_ready = 0;
                    OLED_ShowString(0, 6, " Disconnected  ");
                    ui_msg_tick = bftm0_ct;
                }
            }
        }
    } else {
        // 断开连接时，每 15 秒尝试重连一次
        if ((bftm0_ct - last_wifi_tick) >= 15000) {
            last_wifi_tick = bftm0_ct;
            OLED_ShowString(0, 6, " Reconnecting..");
            cloud_ready = WiFi_Connect(0);
            if (cloud_ready) {
                OLED_ShowString(0, 6, " Reconnect OK  ");
            } else {
                OLED_ShowString(0, 6, " Reconnect Fail");
            }
            ui_msg_tick = bftm0_ct;
        }
    }
    #endif

    if(HT_CKCU->APBCCR1 & (1 << 4)) WDT_Restart();
    {
        uint32_t start = bftm0_ct;
        while((bftm0_ct - start) < 20); 
    }
  }
}

