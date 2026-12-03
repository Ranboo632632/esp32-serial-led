# 测试记录

记录本项目的编译、烧录与功能验收。

> 环境：Windows 11 / Arduino IDE 2.3.11 / esp32 by Espressif Systems 4.0.0 /
> 开发板 HW-678（模组 ESP32-S3-WROOM-1-N16R8，16 MB Flash + 8 MB Octal PSRAM）/
> 串口 115200 8N1，走板载 CH340

---

## 一、编译记录

| 时间 | 目的 | 结果 |
|---|---|---|
| 分层重构前 | 确认单文件版本可编译 | `Sketch uses 317085 bytes (24%)`，0 error |
| 分层重构后 | 确认拆分未改变行为 | `Sketch uses 317401 bytes (24%)`，0 error 0 warning，字节数与重构前一致 |
| 修改 `CMD_LINE_MAX` 后 | 消除 `LINE_MAX redefined` 警告 | 同样 317401 字节，0 error **0 warning** |

编译命令：

```
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=default" \
  --warnings all \
  firmware/esp32_led
```

**判据**：加 `--warnings all` 时警告数必须为 0，否则不算通过。

---

## 二、烧录记录

| 项目 | 值 |
|---|---|
| 端口 | `COM5`（`USB\VID_1A86&PID_7523`，板载 CH340） |
| 板型设置 | ESP32S3 Dev Module / Flash 16MB / PSRAM OPI / CDC On Boot Disabled |
| 上传速度 | 921600 |
| 写入字节 | 317325 bytes（压缩后 184814） |
| 校验 | `Hash of data verified.` |
| 结束 | `Hard resetting via RTS pin...` |

**注意**：本板自动复位不生效，每次烧录需手动进入下载模式——按住 `BOOT`，点一下 `RST`，松开 `BOOT`，确认串口出现 `boot:0x0 (DOWNLOAD(USB/UART0))` 后再点上传。

---

## 三、上电与硬件自检

板子出厂固件输出的自检日志（用于确认硬件本身完好）：

```
ESP-ROM:esp32s3-20210327
Build:Mar 27 2021
rst:0x1 (POWERON),boot:0x8 (SPI_FAST_FLASH_BOOT)
mode:DIO, clock div:1
 HW-678 ............. v1.28-260918
PSRAM found=1  size=8388608
Flash Chip: 16 MB
GPIO TEST (28 pins)
ALL PASS
```

结论：Flash、PSRAM、GPIO 全部通过，硬件无异常。

---

## 四、功能验收实测

> 下表为**烧录本项目固件后**的实测记录。填写方式：实际看到什么就写什么，与预期不符时在「结论」列写原因。

| 编号 | 操作 | 期望输出 | 实际输出 | 结论 |
|---|---|---|---|---|
| T1 | 按 `RST` 上电 | `READY` | `READY` | 成功 |
| T2 | 发 `STATUS` | `LED=0 COUNT=0` | `LED=0 COUNT=0` | 成功 |
| T3 | 发 `ON` | `OK LED=1`，LED 亮 | `OK LED=1` | 成功 |
| T4 | 发 `OFF` | `OK LED=0`，LED 灭 |`OK LED=0` | 成功 |
| T5 | 发 `on`（小写） | `ERR`，LED 状态不变 | `ERR` | 成功 |
| T6 | 按一次按键 | `BUTTON COUNT=1 LED=0` | `BUTTON COUNT=1 LED=0` | 成功 |
| T7 | 按住按键 3 秒 | **只出现一条** `BUTTON COUNT=2 ...` | BUTTON COUNT=2 | 成功 |
| T8 | 按住期间发 `STATUS` | `LED=0 COUNT=2`，立即响应 | `LED=0 COUNT=2` | 成功 |
| T9 | 发 `RESET` | `OK COUNT=0`，LED 不变 | `OK COUNT=0` | 成功 |
| T10 | 发 40 个字符 | **只回一条** `ERR` | `ERR` | 成功 |
| T11 | 连发三个空行 | 无任何输出 | 无任何输出 | 成功 |
| T12 | 串口行尾改 LF / CRLF | 两种设置行为一致 | 一致 | 成功 |
| T13 | 发 `ECHO ON` 后发 `STATUS` | 先 `>> STATUS`，再 `LED=0 COUNT=0 ECHO=1` | 先 `>> STATUS`，再 `LED=0 COUNT=0 ECHO=1` | 成功 |
| T14 | 发 `ECHO OFF` 后发 `STATUS` | 只有 `LED=0 COUNT=0 ECHO=0` | `LED=0 COUNT=0 ECHO=0` | 成功 |


---

## 五、异常与处理记录

| 现象 | 原因 | 处理 |
|---|---|---|
| 上传卡在 `Connecting......` 后报 `No serial data received` | 本板 DTR/RTS 未接到 EN/IO0，自动复位不生效 | 手动进下载模式：按住 BOOT → 点 RST → 松 BOOT |
| 编译报 `'原始电平一变就重新计时' was not declared` | 注释起始符 `/*` 被输入法打成 `1/0*` | 改用 `//` 行注释 |
| 编译告警 `'LINE_MAX' redefined` | 与 newlib `<limits.h>` 的同名 POSIX 宏冲突 | 改名为 `CMD_LINE_MAX`，三处同步修改 |
| 板载原生 USB 口在本机不枚举 | 该口与本项目无关，未深究 | 全程使用板载 CH340 的 `COM5` |
| 端口报「访问被拒绝」 | 浏览器里开着网页版串口监视器，独占端口 | 关闭网页后重试 |
