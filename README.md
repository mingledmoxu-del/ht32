# HT32 Smart Pet Feeder

基于 `HT32F52352` 的智能宠物喂食系统，仓库同时包含：

- 单片机固件工程
- `uni-app` 移动端界面
- OneNET 云端接入相关配置
- 交接与复现文档

系统支持定时投喂、手动投喂、云端投喂、余粮称重、温湿度采集、宠物活动检测、食盆接近检测，以及 OLED 本地状态显示。

## 仓库结构

```text
.
|-- APP/                      uni-app 客户端工程
|-- HT32F52352_LQFP64/       HT32 固件工程
|   |-- hardware/            业务外设驱动
|   |-- library/             HT32/CMSIS 官方库
|   |-- project/             应用入口与 MDK 工程
|   `-- utilities/           板级与中间件代码
|-- Handover_Notes.md        固件交接说明
|-- Handover_Notes_WiFi_OneNET.md
|-- cfg.ht32                 工程配置文件
`-- README.md
```

## 主要功能

### 固件侧

- `DS1302` 提供实时时钟，用于自动投喂触发
- `Weight` 模块通过 `USART1` 读取余粮重量
- `DHT11` 采集温湿度
- `PIR` 检测宠物活动
- `Proximity` 检测食盆接近状态
- `ULN2003 + 步进电机` 执行投喂动作
- `OLED` 实时显示时间、重量、环境信息和系统状态
- `EEPROM` 仿真保存投喂小时 `feed_hour`
- `ESP-01S + OneNET` 支持属性上报和远程下发

### APP 侧

- 展示余粮、温度、湿度、宠物活动和食盆状态
- 支持远程触发投喂
- 支持设置定时投喂小时
- 轮询 OneNET 属性并展示最近投喂记录

## 关键目录与入口

- 固件主入口：`HT32F52352_LQFP64/project/main.c`
- Keil 工程：`HT32F52352_LQFP64/project/MDK_ARMv5/project.uvprojx`
- WiFi / OneNET 配置：`HT32F52352_LQFP64/hardware/WiFi.h`
- APP 首页：`APP/pages/index/index.vue`
- OneNET Token 生成：`APP/utils/onenet_token.js`
- 引脚与复现文档：`HT32F52352_LQFP64/project/PIN_MAP_AND_REPRO.md`

## 硬件要点

当前工程的关键连接关系如下：

- WiFi `ESP-01S`：`PA8 / PA10`，使用 `USART0`
- 称重模块：`PA4 / PA5`，使用 `USART1`
- OLED：`PC12 / PC13`
- DHT11：`PA7`
- DS1302：`PC5 / PA6 / PC4`
- 步进电机：`PB0 / PA1 / PA2 / PA3`
- 按键：`PD1 / PD2 / PD3 / PB6`

其中时钟配置按 `8MHz HSE` 处理，系统主频运行在 `48MHz`。

## 构建与烧录

### 固件

1. 使用 `Keil MDK5` 打开 `HT32F52352_LQFP64/project/MDK_ARMv5/project.uvprojx`
2. 检查芯片目标为 `HT32F52352`
3. 根据实际硬件确认外设接线
4. 编译并下载到开发板

### APP

1. 使用 `HBuilderX` 打开 `APP/`
2. 检查 `manifest.json` 与页面配置
3. 根据需要运行到模拟器、真机或重新打包

## 云端配置位置

如果需要迁移到新的网络或新设备，优先修改以下位置：

- 固件侧 WiFi / OneNET：`HT32F52352_LQFP64/hardware/WiFi.h`
- APP 侧产品信息：`APP/pages/index/index.vue`
- APP 侧鉴权逻辑：`APP/utils/onenet_token.js`

当前代码中已经写入了示例性的 WiFi、OneNET Product ID、Device Name 和 Token。若仓库用于公开协作或正式部署，建议立即更换。

## 当前注意事项

- `main.c` 里存在启动后强制将 `DS1302` 同步到 `2026-04-09 10:00:00` 的逻辑，正式使用前应恢复为正常时间有效性判断。
- 仓库已通过 `.gitignore` 排除压缩包、APK、HBuilder 打包目录和 Keil 构建产物。
- 称重、WiFi、RTC、投喂逻辑的交接说明在 `Handover_Notes.md` 与 `Handover_Notes_WiFi_OneNET.md`。

## 后续建议

- 补一份实物接线图，便于二次复现
- 将云端密钥迁移到不入库的本地配置
- 为固件启动流程和 OneNET 通信补充调试说明
