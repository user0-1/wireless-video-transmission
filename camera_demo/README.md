# ESP32-S3 摄像头 UDP Demo

## 当前状态

- 固件语言：**C**。
- 目标：ESP32-S3；默认硬件为 **ESP32-S3-WROOM-1-N16R8 + OV2640 DVP**。
- 功能：Soft-AP、OV2640 VGA/QVGA JPEG 采集、SOI/EOI 校验、48 B MJP1 协议头、CRC32、UDP 5000 分片发送。
- ESP-IDF：**v6.1**；依赖：esp32-camera **2.1.7**、esp_jpeg **1.3.2**。
- 已实测完整编译成功；**尚未进行实机烧录、出图和无线性能验证**。

辅助语言说明：`tools/build_demo.ps1` 与 `tools/flash_demo.ps1` 是 Windows 构建/烧录脚本；`tools/udp_receiver.py` 是电脑端接收验证工具。它们不属于设备端固件，设备端功能全部由 C 实现。

## 文件结构

- `main/app_main.c`：初始化、采集循环、统计与帧号管理。
- `main/camera_service.c`：OV2640、PSRAM 帧缓冲与 GPIO 配置。
- `main/wifi_softap.c`：Soft-AP 与 UDP 网络基础。
- `main/mjp1.c`：48 B 协议序列化、CRC32 与 1400 B 分片。
- `main/camera_pins.h`：唯一默认 GPIO 映射。
- `build-proof-esp32s3/`：本次成功构建的固件、配置和链接证据。
- `../方案文档/05_摄像头端Demo_GPIO与原理图设计.md`：GPIO、供电、复位与 PCB 设计说明。

## 编译

ESP-IDF 6.1 在本机不能直接从中文项目路径构建，因此脚本会复制项目到唯一的 ASCII 临时构建目录，再把固件证据复制回本目录。脚本不会删除旧构建目录。

在仓库根目录的 PowerShell 中执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\camera_demo\tools\build_demo.ps1
```

脚本开头会输出：

```text
ASCII_BUILD_STAGE=C:\Temp\camera_udp_demo_日期_时间
```

也可以在 VS Code 中打开这个 ASCII 构建目录，使用乐鑫扩展执行 **ESP-IDF: Build your project**。工作区中文路径直接构建可能触发 CMake 错误，这不是源码编译失败。

## 烧录

先连接 ESP32-S3，确认 Windows 串口号，例如 `COM5`。按住 BOOT、点按 RESET 后松开 BOOT，可手动进入下载模式；具有自动下载电路的开发板通常不需要手动操作。

```powershell
powershell -ExecutionPolicy Bypass -File .\camera_demo\tools\flash_demo.ps1 -Port COM5
```

脚本烧录三个已构建文件：

| Flash 偏移 | 文件 |
|---:|---|
| `0x0` | `bootloader.bin` |
| `0x8000` | `partition-table.bin` |
| `0x10000` | `camera_udp_demo.bin` |

当前实际构建日志给出的烧录参数为 `--flash-mode dio --flash-size 16MB --flash-freq 80m`，脚本与其一致。修改源码后必须先重新构建，再烧录，避免把旧固件写入设备。

## 电脑端接收

1. 让电脑连接设备 Wi-Fi：`ESP32-CAM-DEMO`；演示密码：`12345678`。
2. 设备默认地址为 `192.168.4.1`，视频发往 `192.168.4.255:5000`。
3. 在仓库根目录执行：

   ```bash
   python camera_demo/tools/udp_receiver.py --port 5000
   ```

4. 完整 JPEG 会写入 `received_frames/latest.jpg`；加 `--save-all` 可保存每一帧。

接收工具协议自检：

```bash
python camera_demo/tools/udp_receiver.py --self-test
```

默认 Soft-AP 密码只是隔离实验环境的公开演示值，不是生产安全配置。可通过 `idf.py menuconfig` 的 **Camera UDP Demo** 菜单修改 SSID、密码、目的地址、端口、帧周期、JPEG 质量和 VGA/QVGA。

## 正常启动日志应包含

```text
CRC32 self-test passed
Soft-AP started
Camera ready
Streaming started
```

若出现 `Camera init failed`，优先断电检查模组供电、FPC 方向、GPIO 对应关系、SCCB 上拉和 PSRAM 型号配置，不要先修改无线参数。

## 当前边界

- 单线程采集并立即发送；尚未实现固定 12 槽帧池、双消费者引用计数和 SD 录像。
- 尚未实现 UDP 5001 控制通道、ACK、鉴权和加密。
- UDP 丢包不会重传；缺片帧由电脑端重组器放弃。
- 默认 N16R8 使用 Octal PSRAM；其他 WROOM 料号必须调整 Flash 容量和 PSRAM 模式。
