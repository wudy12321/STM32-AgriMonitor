# STM32-AgriMonitor

设施农业环境远程测控终端

基于 STM32F103C8T6、ESP8266 和 OneNET 的环境监测与远程控制原型。STM32 采集空气温湿度和光照模拟量，通过 ESP8266 接入手机热点，使用 MQTT 上传数据。用户可以在 OneNET 网页查看设备属性、下发 LED 开关指令，并查看执行后的状态。

LED 补光开关控制已完成，当前通过 PC13 板载用户 LED 进行实物演示。

本文说明当前版本的硬件接线、运行方式及已完成的实物验证。

## 技术栈与系统架构

- 主控与驱动采用 C、STM32 HAL、GPIO、ADC、USART 和 SWD。
- ESP8266 运行 AT 2.2.2.0 固件，使用 Wi-Fi 和 MQTT 接入 OneNET。
- 应用使用 JSON 物模型消息，复用项目中的 cJSON 解析库。
- 开发环境为 Keil MDK 与 ARM Compiler 5。

```mermaid
flowchart LR
    DHT["DHT11 / PB0"] --> MCU["STM32F103C8T6"]
    LIGHT["光敏 AO / PA1"] --> MCU
    MCU <-->|USART3 115200| ESP["ESP8266 / AT 2.2.2.0"]
    ESP <-->|Wi-Fi / MQTT| CLOUD["OneNET"]
    CLOUD <--> WEB["网页属性与应用模拟器"]
    MCU --> LED["PC13 板载 LED"]
```

本项目在 STM32 课程示例基础上完成最小系统板适配、传感器联调、OneNET 接入和 LED 控制验证。STM32 HAL、CMSIS 和 cJSON 文件保留各自的版权与许可说明。

## 1. 当前已完成的功能

| 功能 | 实现与验证情况 |
| --- | --- |
| 温湿度采集 | 通过 DHT11 单总线读取温湿度，加入应答检查、读取超时、校验和及无效湿度检查，已上板验证 |
| 光照模拟量采集 | 使用 ADC1 的 PA1 通道读取光敏模块 AO，每次取 8 个样本平均值，已完成遮挡与移开测试 |
| 无线联网 | STM32 通过 USART3 发送 AT 指令，ESP8266 连接 2.4 GHz 手机热点，已验证获得 IP 地址 |
| MQTT 数据上报 | 按 OneNET 物模型格式上传 Temp、Humi、Light 和 LED，检查消息 ID 对应的平台应答，已收到 code=200 |
| LED 远程控制 | 接收 OneNET 的 LED 布尔属性设置，驱动 PC13 板载 LED，并返回执行应答及最新状态，开灯和关灯均已实测 |
| 网页实时显示 | OneNET 设备属性页已显示温度、湿度、光照原始值和 LED 状态 |

`Light` 表示 0～4095 的 12 位 ADC 原始值，单位留空。本次模块实测中，遮挡光敏头后数值升高，移开后回落。

主循环按约 5 秒的周期采集并上报，网络等待会影响实际间隔。LED 指令在串口收发和主循环处理中接收，执行应答与状态上报依次发送。

## 2. 工程入口与目录

### 当前可运行的 Keil 工程

```text
Project1/Projects/MDK/Project1.uvprojx
```

Keil 工程与目标名称均为 `Project1`，主函数位于 `Project1/User/main.c`，包含传感器采集、云端上报和 LED 控制功能。

仓库只保留当前环境采集、OneNET 上报和 LED 控制工程。HAL/CMSIS 是构建这些功能所需的底层依赖，HAL 仅保留当前目标使用的模块。

| 路径 | 内容 |
| --- | --- |
| `README.md` | 项目说明 |
| `Project1/docs/images/` | 云平台截图与实物照片 |
| `tools/prepare_esp8266_at.py` | 从官方镜像生成 GPIO1/GPIO3 串口配置的 AT 固件 |
| `Project1/User/main.c` | 初始化、联网流程、采样与主循环 |
| `Project1/User/user_config.example.h` | 可提交的接入配置模板 |
| `Project1/User/user_config.h` | 本机接入配置，由模板复制后填写，Git 忽略 |
| `Project1/APP/app_onenet.c/.h` | AT 交互、MQTT 消息接收、属性上报、LED 指令处理和应答 |
| `Project1/Drivers/BSP/DHT11/` | DHT11 驱动 |
| `Project1/Drivers/BSP/LIGHT/` | 光敏模块 ADC 驱动 |
| `Project1/Drivers/BSP/LED/` | PC13 板载 LED 驱动 |
| `Project1/Drivers/BSP/WIFI/esp8266_uart.c` | USART3 收发与接收缓冲 |
| `Project1/Drivers/CMSIS/` | Cortex-M3 与 STM32F103xB 的核心、器件定义和启动代码 |
| `Project1/Drivers/STM32F1xx_HAL_Driver/` | 当前 ADC、UART、GPIO、时钟等功能的精简 HAL 依赖 |
| `Project1/Drivers/SYSTEM/delay/` | 延时实现，裸机微秒延时使用 DWT，保持 HAL 系统节拍运行 |
| `Project1/Output/AT_Test/` | 本机编译产物、下载记录和实测日志，Git 忽略 |
| `Project1/ESP8266_AT/` | 本机生成的 AT 固件与备份目录，二进制文件和下载归档由 Git 忽略 |

### 源码阅读顺序

项目应用代码已补充中文注释，说明函数用途、参数含义以及关键处理原因。本次补注释的 C/H 文件采用带 BOM 的 UTF-8 保存，便于 Keil 和 GitHub 识别中文；第三方库保留原有注释与许可说明。

1. `Project1/User/main.c`：启动过程、本地自检、联网和周期采集主循环。
2. `Project1/Drivers/BSP/DHT11/`、`LIGHT/`、`LED/`：读取传感器、判断有效性及控制板载灯。
3. `Project1/APP/app_onenet.h`：读数结构与应用接口；再看 `.c` 中的上报、分包解析和指令应答。
4. `Project1/Drivers/BSP/WIFI/esp8266_uart.c`：中断接收、软件缓冲和主循环取数。
5. `Project1/Drivers/SYSTEM/`：时钟、延时和调试串口，理解五秒采样与通信超时的时间基准。

## 3. 硬件与接线

### 硬件清单

| 器件 | 用途 |
| --- | --- |
| STM32F103C8T6 最小系统板 | 主控、采集、数据处理及 GPIO 控制 |
| ESP8266 开发板 | AT 固件联网与 MQTT 通信 |
| 三针 DHT11 模块 | 空气温湿度采集 |
| 带 AO、DO 的光敏电阻模块 | 通过 AO 输出模拟电压 |
| PC13 板载用户 LED | LED 补光开关控制演示 |
| ST-Link | 通过 SWD 下载 STM32 程序 |
| USB 转串口模块 | 查看 STM32 的 USART1 调试日志 |
| 面包板、杜邦线及 USB 线 | 连接与供电 |

### 接线表

接线前先断电，按照模块上的接口丝印确认端子。

| 模块接口 | 连接位置 | 说明 |
| --- | --- | --- |
| ESP8266 RX / GPIO3 | STM32 PB10 | USART3 TX，主控发送到 ESP8266 |
| ESP8266 TX / GPIO1 | STM32 PB11 | USART3 RX，主控接收 ESP8266 应答 |
| ESP8266 GND | STM32 GND | 共地 |
| DHT11 VCC | STM32 3.3V | 模块供电 |
| DHT11 DAT | STM32 PB0 | 单总线数据 |
| DHT11 GND | STM32 GND | 共地 |
| 光敏模块 VCC | STM32 3.3V | 模块供电 |
| 光敏模块 AO | STM32 PA1 | ADC1 通道 1 |
| 光敏模块 GND | STM32 GND | 共地 |
| 板载用户 LED | STM32 PC13 | 低电平点亮，高电平熄灭 |
| USB 转串口 RXD | STM32 PA9 | 接收 USART1 调试输出 |
| USB 转串口 GND | STM32 GND | 共地 |
| ST-Link SWDIO | STM32 PA13 | SWD 数据 |
| ST-Link SWCLK | STM32 PA14 | SWD 时钟 |
| ST-Link GND | STM32 GND | 调试器共地 |

STM32 与 ESP8266 各自使用稳定供电，并连接 GND。ESP8266 开发板可通过自身 USB 接口供电。DHT11 和光敏模块接 STM32 的 3.3V。调试日志通过 USB 转串口的 RXD、GND 两根线查看。

本次光敏采集使用 AO 模拟输出。ADC 时钟配置为 12 MHz，采样时间为 239.5 个 ADC 时钟周期。

## 4. 软件环境与接入配置

### 软件环境

- Keil MDK，当前工程使用 ARM Compiler 5。
- 本机验证编译器为 V5.06 update 7，build 960。
- 工程使用 STM32 HAL 库，相关驱动与 cJSON 源码位于项目内。
- ST-Link 调试接口选择 SWD。
- 调试串口和 ESP8266 AT 串口均为 115200、8 位数据位、无校验、1 位停止位、无流控。

### ESP8266 固件

已验证的 AT 固件版本为 `2.2.2.0`。当前配置的 AT 指令口为 TX GPIO1、RX GPIO3，对应开发板上标注的 TX、RX。

固件二进制由 Git 忽略。已刷入此版本且串口配置一致的开发板可直接使用。需要重刷时，从 [Espressif ESP-AT v2.2.2.0 官方发布](https://github.com/espressif/esp-at/releases/tag/v2.2.2.0_esp8266) 下载并解压 `ESP-WROOM-02-AT-V2.2.2.0.zip`，找到其中 `factory/factory_WROOM-02.bin`。使用 Python 3 在仓库根目录运行以下命令，输入路径按解压位置替换。

```powershell
python tools/prepare_esp8266_at.py "C:/path/to/factory/factory_WROOM-02.bin"
```

脚本先校验官方输入镜像的 SHA-256，再修改工厂参数区五个串口引脚配置字节，采用 TX=GPIO1、RX=GPIO3，CTS、RTS 和发送控制脚禁用。其他字节保持不变，输出已存在时拒绝覆盖。生成的完整镜像位于以下路径。

```text
Project1/ESP8266_AT/factory_WROOM-02_V2.2.2.0_USB_UART.bin
```

整合镜像的烧录起始地址为 `0x00000000`，镜像大小为 2 MB。本次开发板识别到的 Flash 容量为 4 MB。该镜像已配置为板载 USB 串口对应的 GPIO1、GPIO3。

官方镜像包含默认测试证书材料；仓库提供来源与配置脚本，下载的原镜像和生成的镜像均留在本机。

配套镜像的 SHA-256 如下。

```text
eaa66aa765fd9d8dde39c443567910082c9aebbc1a4b5e1b9cfcd4174a42fa63
```


### Wi-Fi 与 OneNET 配置

先在仓库根目录执行以下 PowerShell 命令，生成本地配置文件。

```powershell
Copy-Item Project1/User/user_config.example.h Project1/User/user_config.h
```

然后在 `Project1/User/user_config.h` 中填写自己的接入参数。本地配置由 Git 忽略，仓库提交 `user_config.example.h` 配置模板。以下示例使用占位符。

```c
#define WIFI_SSID "YOUR_2G4_WIFI"
#define WIFI_PWD  "YOUR_WIFI_PASSWORD"

#define ONENET_PROID       "YOUR_PRODUCT_ID"
#define ONENET_DEVICE_NAME "YOUR_DEVICE_NAME"
#define ONENET_ACCESS_KEY  "YOUR_DEVICE_TOKEN"

#define ONENET_MQTT_TCP_SERVER "mqtts.heclouds.com"
#define ONENET_MQTT_TCP_PORT   1883
```

`ONENET_ACCESS_KEY` 在当前工程中保存 MQTT 登录 Token。Token 中的产品、设备和有效期需要与实际接入环境一致。

ESP8266 连接可上网的 2.4 GHz 手机热点或路由器。电脑可以使用自己的网络，通过 USB 转串口查看设备日志。

本地配置、STM32 编译产物、运行日志和设备原固件备份已列入 `.gitignore`。使用自己的账号填写配置并重新编译，提交配置模板时保留占位符。

## 5. OneNET 物模型与通信

在 OneNET 创建 MQTT 接入产品和设备，并配置以下属性。标识符与代码中的大小写保持一致。

| 名称 | 标识符 | 类型 | 读写类型 | 单位或取值 |
| --- | --- | --- | --- | --- |
| 温度 | `Temp` | int32 | 只读 | ℃ |
| 湿度 | `Humi` | int32 | 只读 | %RH |
| 光照原始值 | `Light` | int32 | 只读 | 0～4095，单位留空 |
| LED 灯 | `LED` | bool | 读写 | true 开灯，false 关灯 |

数据上报和控制使用以下主题。

| 方向 | MQTT 主题 |
| --- | --- |
| 设备上报属性 | `$sys/{产品ID}/{设备名}/thing/property/post` |
| 平台回复上报结果 | `$sys/{产品ID}/{设备名}/thing/property/post/reply` |
| 平台设置 LED 属性 | `$sys/{产品ID}/{设备名}/thing/property/set` |
| 设备回复执行结果 | `$sys/{产品ID}/{设备名}/thing/property/set_reply` |

程序为上报消息分配 ID，并检查对应的平台应答。平台返回 `code=200` 后，串口打印 `[CLOUD PASS]`。

收到 LED 布尔属性设置后，程序驱动 PC13，返回相同指令 ID 的执行应答，并再次上报 LED 状态。传感器读取通过校验后，相应数值会加入本轮上报。

## 6. 编译、下载与运行

1. 从配置模板生成本地 `user_config.h`，填写 Wi-Fi 和 OneNET 参数，再按接线表连接硬件。
2. 开启 2.4 GHz 热点，确认热点可以访问互联网。
3. 使用 Keil 打开 `Project1/Projects/MDK/Project1.uvprojx`，选择目标 `Project1`。
4. 编译工程，使用 ST-Link/SWD 下载程序。下载完成后按一次 STM32 的 RESET 键启动。
5. 打开 USB 转串口对应的 COM 口，设置 115200、8N1、无流控。本机验证时使用 COM15，其他电脑按实际枚举的端口选择。
6. 用户 LED 先闪烁三次后熄灭，随后打印传感器读数，并连接热点和 OneNET。
7. 出现 `[READY]` 后，设备周期上报属性。在 OneNET 的设备详情页查看四项属性的最新值。
8. 在设备调试的应用模拟器中，将 `LED` 设置为 true 或 false，观察实物亮灭、执行应答和网页状态更新。

编译生成的 STM32 固件位于以下路径。

```text
Project1/Output/AT_Test/Project1.hex
```

正常日志会出现以下内容，具体读数随环境变化。

```text
[DHT11 PASS] Temp=22 C, Humi=49 %RH
[LIGHT PASS] ADC=998 on PA1, averaged over 8 samples
[READY] OneNET telemetry and LED control subscriptions established
[CLOUD REPLY] id=1 code=200
[LED APPLIED] id=1 LED=1 PC13=0
[LED ACK] id=1 code=200
```

## 7. 实物与演示记录

### 实物搭建

面包板上连接 STM32 最小系统板、ESP8266 开发板、DHT11 和光敏模块，通过 ST-Link 下载程序，通过 USB 转串口查看日志。

![STM32、ESP8266、DHT11 和光敏模块实物搭建](Project1/docs/images/hardware-setup.jpg)

### 云端属性显示

OneNET 设备属性页显示湿度、LED 状态、光照原始值和温度。图中这次实测为温度 21℃、湿度 50%RH、光照原始值 1126、LED 关闭，四项属性均有本次运行的更新时间。

![OneNET 温湿度、光照原始值和 LED 状态](Project1/docs/images/onenet-device-properties.png)

### LED 远程控制与执行应答

应用模拟器分别下发 `LED=true` 和 `LED=false`。截图记录了两次设置请求，以及设备返回的 `code=200`、`msg=success` 执行应答。实物测试已确认开灯和关灯，后续属性上报同步 LED 状态。

![OneNET LED 开关指令与设备成功应答](Project1/docs/images/onenet-led-control.png)

### 本次实测结果

| 检查项 | 结果与记录 |
| --- | --- |
| STM32 与 ESP8266 通信 | AT、固件版本查询和 MQTT 配置指令均成功 |
| 温湿度采集与上报 | 读到有效温湿度，平台对消息 ID 对应的上报返回 code=200 |
| 光敏遮挡测试 | 遮挡前约 1000，遮挡时最高记录为 3096，移开后回落至约 1300，数据上报成功 |
| LED 开灯 | 收到云端 true 指令，PC13 输出低电平，用户确认灯亮，执行应答与状态上报成功 |
| LED 关灯 | 用户确认灯灭，平台截图记录成功应答，后续持续上报 LED=false |
| 上传前编译检查 | 本机配置和仅含待上传文件的干净副本均完整重新编译为 0 错误、5 条警告，警告来自原 cJSON 源码。干净副本由配置模板生成占位配置，验证源码与工程依赖完整性 |

本次整理未重新烧录，以上实物验证结果来自此前的联调记录。

本机实测日志保存在 `Project1/Output/AT_Test/`，该目录由 Git 忽略。仓库中的验证依据包括上述实物照片、云端截图和日志摘录。

## 8. main 与 dev 分支

| 分支 | 用途 |
| --- | --- |
| `main` | 已验证的稳定展示版本，用于提供给 HR 和技术面试官 |
| `dev` | 日常开发、代码优化及问题修复 |

日常开发从 `dev` 开始，提交前查看差异和暂存内容。

```powershell
git switch dev
git pull --ff-only origin dev
git status
git diff
git add .
git diff --cached
git commit -m "fix: improve sensor read diagnostics"
git push origin dev
```

完成功能验证后，将 `dev` 合并到 `main`，再同步两个分支。

```powershell
git switch main
git pull --ff-only origin main
git merge --no-ff dev -m "merge: integrate verified development changes"
git push origin main
git switch dev
git merge --ff-only main
git push origin dev
```

提交信息采用 `feat:`、`fix:`、`docs:`、`refactor:` 或 `chore:` 前缀，后面写清具体改动。建议在 GitHub 通过面向 `main` 的 Pull Request 查看差异与验证记录。
