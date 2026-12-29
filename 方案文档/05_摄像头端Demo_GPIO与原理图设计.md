# 05 摄像头端 Demo：GPIO、原理图与烧录设计

## 结论先行

本 Demo 的硬件基线固定为 **ESP32-S3-WROOM-1-N16R8 + OV2640 DVP 摄像头模组**。固件使用 C 编写，已在 ESP-IDF v6.1 下完整编译通过；应用固件为 895,104 B，烧录地址为 `0x10000`。当前只证明了“源码、依赖、链接和固件打包正确”，**没有接板验证供电、SCCB 探测、实际出图、烧录启动或无线帧率**。

本文是原理图和 PCB 的设计输入，不是已经打样验证的 CAD 原理图。默认 GPIO 与 [camera_pins.h](D:/项目/项目3；无线图传/camera_demo/main/camera_pins.h) 一一对应；任何改线都必须同步修改该头文件并重新编译。

## 1. 已验证结果与边界

| 项目 | 当前结果 | 证据/状态 |
|---|---|---|
| ESP-IDF | v6.1；实际输出 `v6.1-dirty` | 已运行版本命令 |
| 目标芯片 | ESP32-S3 | `sdkconfig`: `CONFIG_IDF_TARGET="esp32s3"` |
| Flash 配置 | 16 MB，80 MHz | `sdkconfig` 实测 |
| PSRAM 配置 | Octal，80 MHz | `sdkconfig`: `CONFIG_SPIRAM_MODE_OCT=y` |
| 摄像头 | OV2640 DVP、JPEG、VGA 默认 | 编译通过，未实机出图 |
| 帧缓冲 | 2 个，位于 PSRAM | 源码配置，未测运行时水位 |
| 网络 | Soft-AP；UDP 5000；目的 `192.168.4.255` | 编译通过，未做无线实测 |
| 应用固件 | 895,104 B（`0xDA880`） | 链接和打包成功 |
| 分区余量 | 153,472 B（`0x25780`，15%） | 构建工具实测；895,104 + 153,472 = 1,048,576 B |
| 接收工具 | 乱序重组、CRC 损坏检测自检通过 | Python 主机工具，不是设备固件 |
| 实机烧录 | 未执行 | 需要具体板卡和串口 |

固件 SHA-256：

- `camera_udp_demo.bin`: `d84d096bf31da0d09dd167f8d7693482bd8f443b8bbcfa97165cd4f2e8ea44d2`
- `bootloader.bin`: `039e24696220302a041cb75cd1c41b165c2a89faa677b69f12374f619958b68b`
- `partition-table.bin`: `7f00b6c042a89b15b0cac534f82ed988caf29278ff5700b0c511eb1b5bb7c820`

## 2. 模组与摄像头选型约束

ESP32-S3-WROOM-1-N16R8 的官方定义为 **16 MB Quad SPI Flash + 8 MB Octal SPI PSRAM**；模组工作电压范围为 3.0～3.6 V。R8 模组的 Octal PSRAM 会占用 GPIO33～GPIO37，因此本设计不把这些引脚分配给摄像头、SD 或按键。Espressif ESP32-S3-WROOM 数据手册: 2026-12-29(https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)

摄像头采用带 DVP 并口和硬件 JPEG 输出能力的 **OV2640 完整模组**。不要把“模组”和“裸 OV2640 传感器”混为一谈：

- 完整模组可能带有所需稳压、电平接口和连接器，但必须以其规格书确认是否允许单路 3.3 V 输入。
- 裸传感器通常涉及不同的模拟、核心和 I/O 电源域及上电时序，不能把所有电源脚直接并到 3.3 V。
- FPC 的物理脚号没有通用标准。本文只定义 **信号名到 GPIO** 的关系，不定义某款 FPC 的第 1～24 脚；画板时必须按实际模组规格书逐脚映射。
- 如果模组自带 XCLK 晶振/振荡器，不得与 ESP32-S3 的 XCLK 输出形成两个驱动源对顶。

## 3. 摄像头 GPIO 完整对应表

以下默认映射取自 esp32-camera v2.1.7 的 `BOARD_ESP32S3_WROOM` 示例，本项目据此形成自定义板引脚表。它**不代表所有名为 ESP32-S3-WROOM 的开发板都已这样接线**。Espressif esp32-camera v2.1.7 引脚表: 2026-12-29(https://github.com/espressif/esp32-camera/blob/v2.1.7/examples/camera_example/main/camera_pinout.h)

| ESP32-S3 GPIO | 摄像头网络名 | 方向（相对 ESP32-S3） | 功能 | 原理图要求 |
|---:|---|---|---|---|
| 38 | `CAM_PWDN` | 输出 | 摄像头电源关断控制；具体有效电平按模组规格书 | 建议预留 100 kΩ 下拉，使默认不进入高电平关断；若模组定义不同则修改 |
| 6 | `CAM_VSYNC` | 输入 | 帧同步，标识一帧有效视频时序边界 | 直接连接，短走线、完整地参考 |
| 7 | `CAM_HREF` | 输入 | 行有效/有效数据窗口指示 | 直接连接，避免跨分割地 |
| 13 | `CAM_PCLK` | 输入 | 像素时钟，D0～D7 由它采样 | 摄像头端预留 22～33 Ω 串联阻尼位置 |
| 15 | `CAM_XCLK` | 输出 | ESP32-S3 给摄像头的 20 MHz 主时钟 | MCU 端预留 22～33 Ω 串联电阻；单点、短走线 |
| 4 | `CAM_SIOD` | 双向/开漏等效 | SCCB 数据，用于读写传感器寄存器 | 上拉到摄像头 I/O 电压；3.3 V I/O 模组可从 4.7 kΩ 起步 |
| 5 | `CAM_SIOC` | 输出/时钟 | SCCB 时钟 | 与 SIOD 同电压域上拉；避免长跳线 |
| 11 | `CAM_D0` | 输入 | 并口像素/JPEG 数据 bit0 | D0～D7 不得互换 |
| 9 | `CAM_D1` | 输入 | 数据 bit1 | 短走线，避免与 XCLK 长距离平行 |
| 8 | `CAM_D2` | 输入 | 数据 bit2 | 同上 |
| 10 | `CAM_D3` | 输入 | 数据 bit3 | 同上 |
| 12 | `CAM_D4` | 输入 | 数据 bit4 | 同上 |
| 18 | `CAM_D5` | 输入 | 数据 bit5 | 同上 |
| 17 | `CAM_D6` | 输入 | 数据 bit6 | 同上 |
| 16 | `CAM_D7` | 输入 | 数据 bit7 | 同上 |
| 未占用 GPIO | `CAM_RESET_N` | 本固件不驱动 | 硬件复位输入 | 代码 `pin_reset=-1`，驱动使用软件复位；模组 RESET# 按其规格书固定到正常电平 |

### 3.1 为什么 `pin_reset=-1` 仍需画 RESET 电路

`pin_reset=-1` 只表示 esp32-camera 不占用 MCU GPIO 控制复位，并不表示摄像头 RESET# 可以悬空。若使用完整模组，应按其原理图确认 RESET# 已有偏置；若自画摄像头小板，可按传感器规格书设计上拉和复位延时，预留 10 kΩ 上拉及测试点，而不是直接悬空。

### 3.2 DVP 数据序不能猜

驱动配置明确使用 `.pin_d0=11` 至 `.pin_d7=16` 的逐位映射。若 D0～D7 顺序接反，SCCB 仍可能正常检测到传感器，但图像会严重异常；因此“能读到 Sensor PID”不能证明数据总线接线正确。

## 4. 其他功能 GPIO 与预留表

以下除 UART0、USB、EN 和 BOOT 外，均是本项目的**硬件预留建议**，不代表当前 C Demo 已实现对应软件功能。

| GPIO | 网络名 | 当前/规划用途 | 软件状态与注意事项 |
|---:|---|---|---|
| 43 | `UART0_TXD` | 下载、启动日志和运行统计 | 当前 IDF 默认日志口；USB-UART 的 RXD 接此脚 |
| 44 | `UART0_RXD` | UART 下载与调试输入 | USB-UART 的 TXD 接此脚 |
| 19 | `USB_D-` | ESP32-S3 原生 USB | 与摄像头 GPIO 不冲突；预留 22/33 Ω 串联位置 |
| 20 | `USB_D+` | ESP32-S3 原生 USB | 与 GPIO19 成对布线 |
| 0 | `BOOT` | 上电/复位时选择下载模式 | 上拉并提供按键到 GND；不要加大电容 |
| EN | `ESP_EN` | 模组使能与复位 | 不能悬空；建议 10 kΩ + 1 µF RC 起步并实测 |
| 14 | `SD_CLK` | 预留 SDMMC 时钟 | 当前固件未实现 SD |
| 21 | `SD_CMD` | 预留 SDMMC 命令 | 按 SD/SDIO 设计加上拉 |
| 47 | `SD_D0` | 预留 SDMMC 1-bit 数据 | 当前固件未实现 SD |
| 39 | `SD_D1` | 预留 4-bit 扩展 | 1-bit Demo 可不接 |
| 40 | `SD_D2` | 预留 4-bit 扩展 | 1-bit Demo 可不接 |
| 41 | `SD_D3` | 预留 4-bit 扩展 | 注意卡座/上拉状态 |
| 42 | `SD_DETECT` | 预留卡检测输入 | 按卡座开关类型决定上拉/下拉 |
| 48 | `STATUS_LED` | 预留状态灯 | 当前固件未驱动；串联限流电阻 |

UART0 默认就是 GPIO43/44，适合下载和日志；ESP32-S3 的 USB D-/D+ 分别可使用 GPIO19/20，官方建议预留 22/33 Ω 串联电阻位置。Espressif ESP32-S3 硬件设计指南—UART/USB: 2026-12-29(https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)

### 4.1 禁用和谨慎使用的 GPIO

- **GPIO33～GPIO37：禁用。** N16R8 的 Octal PSRAM 使用这些引脚，不得再连接 SD、LED、按键或摄像头。
- **GPIO0、GPIO3、GPIO45、GPIO46：启动绑带脚。** 本 Demo 的摄像头表没有占用它们；后续扩展也不能只考虑运行态，还要核对复位采样电平。
- **模组内部 Flash/PSRAM 信号：不可复用。** 不要根据裸芯片 GPIO 图自行把模组未引出的内部信号当作普通 IO。
- **GPIO19/20：已留给 USB。** 后续若改作其他用途，必须放弃相应原生 USB 功能。

官方列出的启动绑带脚为 GPIO0、GPIO3、GPIO45、GPIO46；GPIO0 与 GPIO46 的组合决定 SPI Boot 或下载启动。Espressif ESP32-S3-WROOM 数据手册—Boot Configurations: 2026-12-29(https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)

## 5. 原理图总体结构

```mermaid
flowchart LR
    VIN[5 V 输入] --> PWR[保护 + 3.3 V 稳压]
    PWR --> MOD[ESP32-S3-WROOM-1-N16R8]
    PWR --> CAM[OV2640 完整 DVP 模组]
    MOD -->|XCLK 20 MHz| CAM
    CAM -->|PCLK / VSYNC / HREF / D0..D7| MOD
    MOD <-->|SCCB SIOD / SIOC| CAM
    MOD <-->|UART0 / 原生 USB| DBG[下载与调试接口]
    MOD -->|SDMMC 预留| SD[microSD 卡座]
    MOD --> RF[模组 PCB 天线或外接天线]
```

### 5.1 电源入口与 3.3 V 轨

乐鑫对单路 3.3 V ESP32-S3 系统的一般建议是输出电流不低于 500 mA，并在电源入口设置 ESD 和至少 10 µF 电容；本项目还要叠加摄像头和未来 SD 写入负载，因此首版把 **3.3 V 稳压器 1 A 峰值能力**作为工程预留，而不是实测功耗结论。Espressif ESP32-S3 硬件设计指南—Power Supply: 2026-12-29(https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)

原理图建议：

1. `5V_IN` 入口设置过流、反接和 ESD 保护；若使用 USB-C，仅作为设备受电端时按规范配置 CC1/CC2 的 5.1 kΩ 下拉。
2. 3.3 V 稳压器输入、输出电容按所选芯片数据手册布置，不能只照抄容量而忽略 ESR 和稳定性要求。
3. 模组 3V3 附近放置 10 µF + 100 nF；摄像头连接器附近放置 10 µF + 100 nF，并保证短回路。
4. 摄像头若是多电源裸传感器方案，必须另画各电源域、时序和去耦，不得套用“完整模组单路 3.3 V”电路。
5. 预留 3.3 V 电流测量位置、电源测试点和 GND 测试点；测试 Wi-Fi 发射、摄像头采集及未来 SD 写入并发时的跌落和复位。

### 5.2 EN 复位与 BOOT 下载

- `ESP_EN`：10 kΩ 上拉到 3.3 V，1 µF 到 GND 作为初始 RC；RESET 按键将 EN 拉低。EN 走线短，不能悬空。
- `BOOT`：GPIO0 上拉到 3.3 V，BOOT 按键将 GPIO0 拉低；不要加大电容。
- 手动下载：上电/复位时保持 BOOT 低，释放复位后再释放 BOOT，使 GPIO0=0、GPIO46 保持默认低。
- 自动下载：可按乐鑫下载指南用 USB-UART 的 DTR/RTS 控制 EN 与 GPIO0；首版必须同时保留手动按键，便于自动电路失效时恢复。

乐鑫建议 CHIP_PU/EN 的常用 RC 初值为 10 kΩ 和 1 µF，同时指出慢速或不稳电源需要额外电源监控；GPIO0 不建议加大电容。Espressif ESP32-S3 硬件设计指南—Reset/Strapping: 2026-12-29(https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)

### 5.3 摄像头连接器与去耦

J1 使用与实际 OV2640 模组一致的 FPC/板对板连接器。原理图网络至少包含：

```text
CAM_3V3 / CAM_IO_VDD（若模组独立要求）
GND
CAM_PWDN / CAM_RESET_N
CAM_XCLK / CAM_PCLK / CAM_VSYNC / CAM_HREF
CAM_SIOD / CAM_SIOC
CAM_D0 ... CAM_D7
```

必须在图纸显著位置写明：

- FPC 接触面方向、1 脚标记、屏蔽层接地方案；
- 摄像头模组型号和原理图版本；
- I/O 电压与允许的电源输入；
- RESET# 和 PWDN 的有效电平及默认偏置；
- 是否允许热插拔。首版默认**断电插拔 FPC**。

### 5.4 SCCB 上拉

如果模组确认使用 3.3 V I/O，可在主控板为 `CAM_SIOD`、`CAM_SIOC` 各预留 4.7 kΩ 上拉到 3.3 V。若模组已带上拉，应计算并联后的总阻值，必要时取消主板电阻。若 I/O 是 1.8 V，不能上拉到 3.3 V，需要按模组规格书决定电平转换和供电。

SCCB 只证明寄存器通信正常，不能验证 DVP 数据、电源完整性和图像时序；调试应分阶段记录“探测传感器 → 初始化 → 帧获取 → JPEG 校验 → UDP 发送”。

### 5.5 UART 与原生 USB

首版建议两种调试路径至少保留一种，最好都预留：

- USB-UART：交叉连接 TX/RX，共地；外部 USB-UART 使用 3.3 V 逻辑，不能使用 RS-232 电平或 5 V 直接驱动。
- 原生 USB：GPIO19→D-、GPIO20→D+，22/33 Ω 串联位置靠近模组；接口处加低电容 ESD，D+/D- 短且成对。

### 5.6 microSD 预留

当前 C Demo 没有 SD 代码，但原理图可按 GPIO14/21/47 预留 SDMMC 1-bit。CMD 与数据线按 SD/SDIO 规范配置上拉，信号线上预留串联电阻位置。若后续启用 4-bit，再使用 GPIO39/40/41；不要改动 N16R8 已占用的 GPIO33～37。

### 5.7 天线区域

使用 WROOM-1 PCB 天线版本时，按模组数据手册保持天线净空，底板不在天线区铺铜、走线或放金属件；摄像头 FPC、SD 金属壳、电池和高 di/dt 电源回路远离天线。使用 WROOM-1U 时，外接天线与馈线固定，首版不要带电在无天线状态下做 Wi-Fi 发射测试。

## 6. PCB 布局与信号完整性

1. 摄像头与模组尽量同板或使用短 FPC；面包板长杜邦线只用于低速排障，不作为 20 MHz XCLK 的可靠最终形态。
2. XCLK 是最主动的时钟源，MCU 端串联 22～33 Ω 位置靠近 GPIO15；PCLK 的阻尼位置靠近摄像头输出端。
3. D0～D7、PCLK、VSYNC、HREF 下方保持连续地参考，避免跨电源/地分割；首版不必宣称严格等长，但应减少长度差、过孔和支路。
4. SCCB 与 XCLK/PCLK 不要长距离紧贴平行走线；必要时用地线或间距降低串扰。
5. 去耦电容靠近负载电源脚，先经电容再到负载形成短回流；模组 EPAD/GND 按封装建议充分接地和散热。
6. 预留 `CAM_XCLK`、`CAM_PCLK`、`CAM_VSYNC`、`CAM_SIOC`、`3V3`、`ESP_EN` 测试点，便于示波器/逻辑分析仪定位花屏。

## 7. 软件配置与硬件的一致性

默认源码配置：

```text
像素格式：JPEG
分辨率：VGA 640×480（可改 QVGA 320×240）
XCLK：20 MHz
JPEG quality：12（数值越小通常质量越高、帧越大）
帧缓冲：2，PSRAM
抓取策略：CAMERA_GRAB_LATEST
CPU：240 MHz
PSRAM：Octal 80 MHz
Flash：16 MB 80 MHz
```

若实际模组不是 N16R8：

| 实际模组示例 | 必须修改的配置 |
|---|---|
| N8R2 | Flash 8 MB；PSRAM Quad；不能沿用 Octal 配置 |
| N16R2 | Flash 16 MB；PSRAM Quad |
| N8R8 | Flash 8 MB；PSRAM Octal |
| 无 PSRAM 型号 | 本 Demo 当前帧缓冲策略不适用，需重新设计帧缓冲，不能只改一个容量字段 |

## 8. 构建与烧录入口

详细命令见 [camera_demo/README.md](D:/项目/项目3；无线图传/camera_demo/README.md)。本机工作区含中文，构建脚本会先复制到 ASCII 临时目录，再将产物复制回工作区。

烧录文件：

| 偏移 | 文件 | 当前大小 |
|---:|---|---:|
| `0x0` | `bootloader.bin` | 22,560 B |
| `0x8000` | `partition-table.bin` | 3,072 B |
| `0x10000` | `camera_udp_demo.bin` | 895,104 B |

使用 `tools/flash_demo.ps1 -Port COMx`，脚本参数与实际构建日志一致：`dio / 16MB / 80m`。执行烧录前必须确认串口号和目标板，避免误写其他设备。

## 9. 首次上板验证顺序

1. **不插摄像头**：检查 3.3 V、EN、GPIO0 默认电平；确认能进入 UART 下载模式。
2. **烧录并看日志**：应先看到 CRC32 自检和 Soft-AP 启动；若 PSRAM 初始化失败，先核对模组料号和 Quad/Octal 配置。
3. **断电接摄像头**：确认 FPC 方向和电源后上电；检查是否读到传感器 PID。
4. **只验证采集**：观察 `Camera ready` 与周期统计；若花屏，先查 XCLK/PCLK/DVP、供电和地，不先改 UDP。
5. **电脑接收**：连接 `ESP32-CAM-DEMO`，运行 `udp_receiver.py`，检查 `latest.jpg` 是否可解码。
6. **连续测试**：至少记录 1000 帧的帧长分布、坏帧、发送错误和内存水位；当前 5 秒日志只是基础计数。
7. **性能验收**：30 fps、VGA 150 ms 和距离仍是后续实测目标，不能由“编译成功”推导。

## 10. 常见故障定位

| 现象 | 优先检查 |
|---|---|
| 完全无串口日志 | 串口 TX/RX 是否交叉、共地、EN 是否拉高、下载/运行模式、3.3 V |
| 反复 brownout/reset | 稳压能力、入口线损、10 µF/100 nF 布局、Wi-Fi 与摄像头同时工作时的电压跌落 |
| PSRAM 初始化失败 | 实际模组是 R2 还是 R8；Quad/Octal 是否匹配；Flash 容量是否选对 |
| `Camera init failed` / 检测不到 | FPC 方向、摄像头供电、RESET#/PWDN、SIOD/SIOC 上拉、GPIO4/5 |
| 能检测传感器但无帧 | XCLK GPIO15、PSRAM、PCLK/VSYNC/HREF、D0～D7 |
| 有帧但严重花屏 | D0～D7 顺序、PCLK 信号完整性、XCLK 串阻、地参考、供电纹波 |
| 电脑收不到包 | 是否连接设备 Soft-AP、防火墙是否放行 UDP 5000、目的地址是否为 `192.168.4.255` |
| 有 UDP 包但无图 | MJP1 CRC、分片丢失、重组 50 ms 超时、JPEG SOI/EOI、接收端日志 |

## 11. 当前未实现内容

本 Demo 是摄像头与无线链路的第一块可编译固件，不是完整 P0—P2 最终版本：

- 未实现 SD 录像、`.mjf/.idx` 和掉电恢复；
- 未实现固定 12 槽逻辑帧池及发送/录像双消费者引用计数；
- 未实现 UDP 5001 控制通道、配置版本切换、ACK 和幂等请求；
- 未实现鉴权、加密、互联网暴露或安全远程控制；
- 未进行实机烧录、1000 帧统计、2 小时内存水位、距离、时延和功耗测试。

下一阶段应先做硬件出图与帧长统计，再拆分采集/发送任务和实现 SD，而不是先承诺 30 fps 或传输距离。
