# HT32F52352_LQFP64 工程引脚与功能说明

本文档用于记录当前工程在 **HT32F52352 LQFP64** 平台上的实际引脚分配、宏定义、初始化方式、模块职责和复现要点。目标是让后续重新接线、重新建工程、重新烧录时，可以直接按本文档恢复当前工程行为。

## 1. 工程概览

这是一个以“**智能投喂/宠物喂食器**”为核心的工程，主流程如下：

1. `DS1302` 提供实时时钟，作为自动投喂触发源。
2. `DHT11` 周期采集温湿度。
3. `Weight` 模块通过串口读取称重传感器数据。
4. `PIR` 和 `Proximity` 提供人体/物体检测s状态。
5. `Key` 提供本地按键控制。
6. `Motor` 驱动步进电机执行投喂。
7. `OLED` 显示当前时间、重量、温湿度、状态信息。
8. `WiFi` 通过 `USART0` 连接 ESP/联网模块，上报 OneNET，并接收下行控制。
9. `EEPROM` 用于保存喂食时间，掉电后可恢复。

## 2. 关键编译与板级配置

当前工程使用的关键配置如下：

- 目标板定义：`USE_HT32F52352_SK`
- 参考板级文件：`utilities/ht32_board.h`
- 实际平台：`HT32F52352`，LQFP64 封装
- 系统时基：`BFTM0`
- 低速/单总线类外设多为软件模拟实现

### 2.1 重要全局配置

- `project/main.c`
  - `WIFI_ISOLATE_MODE = 0`：启用 WiFi/OneNET 功能。
  - `FAKE_TEMP_C = 26`，`FAKE_HUMI_PERCENT = 58`：DHT11 失败时的回退值。
  - `g_feed_hour`：自动投喂小时，默认 `12`，可通过 EEPROM 恢复。
  - `g_cloud_motor_trigger`：云端触发投喂标志。
- `project/ht32f5xxxx_conf.h`
  - `RETARGET_PORT = RETARGET_UART0`：标准库重定向走 `UART0` 配置。
  - `HSE_VALUE = 8000000`：外部晶振按 8 MHz 配置。
- `project/ht32_eeprom_config.h`
  - `EEPROM_EMU_SEQUENTIAL_ADDR = 1`
  - `EEPROM_EMU_LENGTH = 4`
  - `EEPROM_EMU_START_NUM = 2`

### 2.2 当前工程实际用到的外设

- `BFTM0`：毫秒级系统计时和延时
- `USART0`：WiFi 模块通信
- `USART1`：称重模块通信
- `GPIO`：DHT11、DS1302、OLED、按键、PIR、接近、步进电机
- `Flash EEPROM emulation`：保存喂食时间

## 3. 引脚总表

下面是当前工程里真正用到的引脚。表中的“宏定义”是代码里直接引用的符号。

| 功能模块 | 物理引脚 | 宏定义 | 方向/模式 | 作用 |
|---|---|---|---|---|
| OLED_SCL | PC12 | `OLED_SCL_GPIO_PORT`, `OLED_SCL_GPIO_PIN` | 输出，AFIO mode 1 | OLED 软件 I2C 时钟 |
| OLED_SDA | PC13 | `OLED_SDA_GPIO_PORT`, `OLED_SDA_GPIO_PIN` | 输出，AFIO mode 1 | OLED 软件 I2C 数据 |
| DHT11_DATA | PA7 | `DHT11_GPIO_PORT`, `DHT11_GPIO_PIN` | 输入/输出切换，AFIO mode 1，上拉 | DHT11 单总线数据 |
| DS1302_CLK | PC5 | `DS1302_CLK_GPIO_PORT`, `DS1302_CLK_GPIO_PIN` | 输出，AFIO mode 1 | DS1302 时钟 |
| DS1302_DAT | PA6 | `DS1302_DAT_GPIO_PORT`, `DS1302_DAT_GPIO_PIN` | 输入/输出切换，AFIO mode 1 | DS1302 数据 |
| DS1302_RST | PC4 | `DS1302_RST_GPIO_PORT`, `DS1302_RST_GPIO_PIN` | 输出，AFIO mode 1 | DS1302 片选/复位 |
| PIR_INPUT | PC0 | `PIR_INPUT_GPIO_PORT`, `PIR_INPUT_GPIO_PIN` | 输入，AFIO mode 1，下拉 | 人体红外检测输入 |
| PIR_LED | PC14 | `ALARM_LED_GPIO_PORT`, `ALARM_LED_GPIO_PIN` | 输出，AFIO mode 1 | PIR 联动指示灯 |
| PROXIMITY_OUT | PC1 | `PROXIMITY_OUT_GPIO_PORT`, `PROXIMITY_OUT_GPIO_PIN` | 输入，AFIO mode 1 | 接近检测输出信号 |
| PROXIMITY_IN | PC2 | `PROXIMITY_IN_GPIO_PORT`, `PROXIMITY_IN_GPIO_PIN` | 输出，AFIO mode 1 | 接近模块“学习/触发”控制 |
| KEY1 | PD1 | 无单独宏，见 `Key.c` | 输入，上拉 | 本地按键1 |
| KEY2 | PD2 | 无单独宏，见 `Key.c` | 输入，上拉 | 本地按键2 |
| KEY3 | PD3 | 无单独宏，见 `Key.c` | 输入，上拉 | 本地按键3 |
| KEY4 | PB6 | 无单独宏，见 `Key.c` | 输入，上拉 | 本地按键4 |
| MOTOR_IN1 | PB0 | `MOTOR_IN1_GPIO_PORT`, `MOTOR_IN1_GPIO_PIN` | 输出，AFIO mode 1 | 步进电机相位1 |
| MOTOR_IN2 | PA1 | `MOTOR_IN2_GPIO_PORT`, `MOTOR_IN2_GPIO_PIN` | 输出，AFIO mode 1 | 步进电机相位2 |
| MOTOR_IN3 | PA2 | `MOTOR_IN3_GPIO_PORT`, `MOTOR_IN3_GPIO_PIN` | 输出，AFIO mode 1 | 步进电机相位3 |
| MOTOR_IN4 | PA3 | `MOTOR_IN4_GPIO_PORT`, `MOTOR_IN4_GPIO_PIN` | 输出，AFIO mode 1 | 步进电机相位4 |
| WEIGHT_TX | PA4 | `WEIGHT_TX_GPIO_PORT`, `WEIGHT_TX_GPIO_PIN` | 输出，AFIO mode 6 | 称重串口 TX，`USART1` |
| WEIGHT_RX | PA5 | `WEIGHT_RX_GPIO_PORT`, `WEIGHT_RX_GPIO_PIN` | 输入，AFIO mode 6 | 称重串口 RX，`USART1` |
| WIFI_TX | PA8 | `AFIO_GPxConfig(GPIO_PA, AFIO_PIN_8, AFIO_FUN_USART_UART)` | 输出，USART 功能复用 | WiFi 模块串口 TX，`USART0` |
| WIFI_RX | PA10 | `AFIO_GPxConfig(GPIO_PA, AFIO_PIN_10, AFIO_FUN_USART_UART)` | 输入，USART 功能复用 | WiFi 模块串口 RX，`USART0` |

## 4. 模块级详细说明

### 4.1 OLED

文件：

- [hardware/OLED.h](../hardware/OLED.h)
- [hardware/OLED.c](../hardware/OLED.c)

引脚：

- `PC12` -> `OLED_SCL`
- `PC13` -> `OLED_SDA`

工作方式：

- 使用 **软件 I2C**，不是硬件 I2C。
- 初始化时将 `PC12/PC13` 配置为普通 GPIO 输出。
- `OLED_WriteCmd()`、`OLED_WriteData()`、`OLED_ShowString()` 都通过这两根线发数据。

能做什么：

- 显示时间、重量、温湿度、喂食状态、WiFi 状态。
- 投喂时显示倒计时、当前食物重量、运行状态。

注意：

- 这两根脚对时序敏感，不能随便挂高负载外设。
- 如果后续改成硬件 I2C，需要重写整套 `OLED.c`。

### 4.2 DHT11

文件：

- [hardware/DHT11.h](../hardware/DHT11.h)
- [hardware/DHT11.c](../hardware/DHT11.c)

引脚：

- `PA7` -> `DHT11_DATA`

工作方式：

- 单总线，GPIO 输入/输出动态切换。
- 初始化时开启 `PA7` 上拉。
- 采样时先拉低再释放，读回 5 字节数据。

能做什么：

- 读取温度和湿度。
- 支持 `DHT11` 和 `DHT22` 两类传感器，当前默认是 `DHT11`。
- 读取失败时，`main.c` 会回退到假数据：
  - 温度 `26`
  - 湿度 `58`

状态记录：

- `g_dht11_last_error`
- `g_dht11_last_frame[5]`

### 4.3 DS1302

文件：

- [hardware/DS1302.h](../hardware/DS1302.h)
- [hardware/DS1302.c](../hardware/DS1302.c)

引脚：

- `PC5` -> `DS1302_CLK`
- `PA6` -> `DS1302_DAT`
- `PC4` -> `DS1302_RST`

工作方式：

- 三线串行时钟/数据/复位。
- `DAT` 为双向脚，读写时会在输入/输出间切换。
- 使用 BCD 编解码保存时间。

能做什么：

- 获取当前年月日时分秒。
- 设置系统时间。
- 为自动喂食提供日程判断依据。

工程里的实际用途：

- `main.c` 启动时先读 RTC。
- 如果读到的年份不在 `2024~2099`，会自动写入一组默认时间。

### 4.4 PIR

文件：

- [hardware/PIR.h](../hardware/PIR.h)
- [hardware/PIR.c](../hardware/PIR.c)

引脚：

- `PC0` -> `PIR_INPUT`
- `PC14` -> `ALARM_LED`

工作方式：

- `PC0` 为输入，下拉，检测高电平表示有人体活动。
- `PC14` 为输出，用于驱动报警/提示灯。

能做什么：

- `PIR_IsDetected()` 返回是否有人体活动。
- `PIR_Control_LED()` 控制报警灯亮灭。

工程里的实际用途：

- 作为 OLED 第 4 行状态之一：
  - `Pet:Act` / `Pet:Idl`
- 作为云端上报字段 `pir`。

### 4.5 Proximity

文件：

- [hardware/Proximity.h](../hardware/Proximity.h)
- [hardware/Proximity.c](../hardware/Proximity.c)

引脚：

- `PC1` -> `PROXIMITY_OUT`
- `PC2` -> `PROXIMITY_IN`

工作方式：

- `PC1` 为输入，读取接近模块输出。
- `PC2` 为输出，默认保持高电平，用于“学习/触发”控制。

能做什么：

- `Proximity_IsActive()` 判断是否检测到接近物体。
- `Proximity_StartLearning()` 拉低 `PC2` 一段时间再恢复，用于模拟学习触发。

工程里的实际用途：

- 作为 OLED 第 4 行状态之一：
  - `Dish:OK` / `Dish:No`
- 作为云端上报字段 `prox`。

### 4.6 Key

文件：

- [hardware/Key.h](../hardware/Key.h)
- [hardware/Key.c](../hardware/Key.c)

引脚：

- `PD1` -> `KEY1`
- `PD2` -> `KEY2`
- `PD3` -> `KEY3`
- `PB6` -> `KEY4`

工作方式：

- 全部配置为输入并开启上拉。
- 按键为**低电平按下**。
- 代码里做了 20 ms 消抖和松手等待。

能做什么：

- `KEY1`：`Weight_Zero()`，清零称重
- `KEY2`：手动投喂 1 分钟
- `KEY3`：本地同步/重连提示
- `KEY4`：自动喂食小时加 1

工程里的实际用途：

- 是本地交互的核心入口。
- `KEY4` 触发后会把新喂食小时写入 EEPROM。

### 4.7 Weight

文件：

- [hardware/Weight.h](../hardware/Weight.h)
- [hardware/Weight.c](../hardware/Weight.c)

引脚：

- `PA4` -> `WEIGHT_TX`
- `PA5` -> `WEIGHT_RX`

工作方式：

- 使用 `USART1`
- 波特率 `9600`
- `PA4/PA5` 被切换到 `AFIO_MODE_6`

能做什么：

- 接收称重模块上传的数据帧。
- 解析出原始称重值，并做 4 点滑动平均滤波。
- 支持软件清零 `Weight_Zero()`。
- 支持查看最近 8 字节原始缓存 `Weight_GetRaw8()`。

工程里的实际用途：

- 作为 OLED 显示的 `Food: xx.xg`
- 作为云端上报的 `height` 字段
- 在投喂过程中实时刷新剩余食物重量

注意：

- 注释里写的是“USART1”，实际工程确实按 `USART1` 初始化。
- 数据格式是模块自定义协议，不是标准串口文本。

### 4.8 Motor

文件：

- [hardware/Motor.h](../hardware/Motor.h)
- [hardware/Motor.c](../hardware/Motor.c)

引脚：

- `PB0` -> `MOTOR_IN1`
- `PA1` -> `MOTOR_IN2`
- `PA2` -> `MOTOR_IN3`
- `PA3` -> `MOTOR_IN4`

工作方式：

- 四相步进电机驱动。
- 支持半步和全步两种方式。
- 当前主流程使用的是 `Motor_StepFull()`。

能做什么：

- 顺时针/逆时针旋转。
- `Motor_Stop()` 立即释放线圈。

工程里的实际用途：

- 投喂时电机固定旋转 1 分钟。
- 自动投喂、手动投喂、云端投喂共用同一套动作。

### 4.9 WiFi

文件：

- [hardware/WiFi.h](../hardware/WiFi.h)
- [hardware/WiFi.c](../hardware/WiFi.c)

引脚：

- `PA8` -> `USART0_TX`
- `PA10` -> `USART0_RX`

工作方式：

- 使用 `USART0`
- 波特率 `115200`
- 通过 AT 指令控制联网模块
- 中断接收缓存长度 `1024`

能做什么：

- 连接 WiFi AP
- 连接 OneNET MQTT
- 周期上报数据
- 接收云端下行控制

当前上报字段：

- `height`：称重值，单位从原始 `0.1g` 数据换算
- `temp`：温度
- `humi`：湿度
- `pir`：人体活动状态
- `prox`：接近状态
- `motor_flag`：是否处于投喂
- `feed_hour`：当前自动投喂小时

当前下行支持：

- `motor_flag = true`：触发一次云端投喂
- `feed_hour = n`：修改自动投喂小时并回写 EEPROM

联网参数：

- WiFi SSID：`test`
- WiFi 密码：`87654321`
- OneNET Host：`mqtts.heclouds.com`
- OneNET Port：`1883`
- Product ID：`cRYuMEVk34`
- Device ID：`pet`

## 5. `main.c` 运行逻辑记录

文件：

- [project/main.c](../project/main.c)

### 5.1 启动阶段

1. 启动 `BFTM0`。
2. 初始化 OLED。
3. 初始化 DHT11。
4. 初始化 DS1302，并读取时间。
5. 若 DS1302 年份异常，则写入默认时间 `2026-04-02 21:30:00`。
6. 初始化 PIR、Proximity、Key、Weight、Motor。
7. 初始化 EEPROM，并从地址 `0` 读取喂食小时。
8. 如未配置 WiFi 隔离，则初始化 WiFi 并连接 OneNET。

### 5.2 主循环行为

主循环一直执行以下逻辑：

- `WiFi_Update()`：处理云端下行
- `DS1302_GetTime()`：刷新时间
- `Weight_GetResult()`：刷新重量
- 每 2 秒读一次 DHT11
- 到设定小时自动投喂一次
- 云端触发则立即投喂
- 按键触发各类动作
- OLED 刷新显示
- 每 5 秒上传一次云端数据
- 断线时每 15 秒重连一次
- 喂食过程中持续喂狗/保持节拍

### 5.3 投喂动作

`Trigger_Feeding()` 的行为是固定 1 分钟：

1. 清屏并显示 `--- FEEDING ---`
2. 步进电机反向连续运行
3. 每秒刷新剩余时间和称重
4. 结束后停止电机
5. 生成记录字符串，例如：
   - `Auto Feed 1min at 12:30`
   - `Manual Feed 1min at 12:31`
   - `Cloud Feed 1min at 12:32`
6. 非隔离模式下发送记录到云端

## 6. EEPROM 与掉电保持

当前工程通过 `middleware/eeprom_basic.c` 做 Flash 仿真 EEPROM。

实际只保存了一个关键参数：

- `EEPROM_Read(0)` / `EEPROM_Write(0, g_feed_hour)`

用途：

- 掉电后恢复自动投喂小时。

## 7. 可复现接线清单

如果要按当前工程重新接线，最低限度需要下面这些连接：

1. `PA8` <- WiFi 模块 TX
2. `PA10` -> WiFi 模块 RX
3. `PA4` / `PA5` <- 称重模块串口
4. `PC12` / `PC13` <- OLED 软件 I2C
5. `PA7` <- DHT11 数据线
6. `PC4` / `PC5` / `PA6` <- DS1302 三线
7. `PC0` <- PIR 输出
8. `PC1` <- 接近模块输出
9. `PC2` -> 接近模块控制
10. `PD1` / `PD2` / `PD3` / `PB6` <- 四个按键
11. `PB0` / `PA1` / `PA2` / `PA3` -> 步进电机驱动

## 8. 复现时容易踩的点

1. `DHT11` 是单线协议，脚必须保留上拉，且采样时会切换方向。
2. `OLED` 用的是软件 I2C，不是硬件 I2C。
3. `Weight` 和 `WiFi` 分别占用 `USART1` 和 `USART0`，不要混接。
4. `DS1302` 的 `DAT` 既要输出也要输入，不能固定成单向。
5. `Key` 是低电平有效。
6. `PIR` 和 `Proximity` 的有效电平在代码里分别按高/低电平判断。
7. `g_feed_hour` 会写入 Flash 仿真 EEPROM，烧录新程序后若清空 Flash，配置会丢失。
8. 若 WiFi 模块没回 `WIFI GOT IP` 或 `+MQTTCONNECTED`，工程会保持离线状态并重试。

## 9. 建议的二次整理

如果你后续还要继续复现，建议再补两份文档：

1. 一份“**实物接线图**”，直接画出 MCU 引脚到模块的连线。
2. 一份“**启动流程图**”，把 `main.c` 的初始化和主循环拆成流程图。

