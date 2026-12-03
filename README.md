# 串口小灯 + 按键计数器（ESP32-S3）

## 1. 项目目标

用一块 ESP32-S3 开发板，通过**串口命令**控制一个外接 LED 的亮灭，并统计一个外接按键被按下的次数。

具体要求：

- 串口波特率 **115200**，上电后先输出 `READY`
- 支持四条命令，**区分大小写**：
  - `ON` → 点亮 LED，回 `OK LED=1`
  - `OFF` → 熄灭 LED，回 `OK LED=0`
  - `STATUS` → 回 `LED=<0|1> COUNT=<n>`
  - `RESET` → 计数清零，回 `OK COUNT=0`
- 其它任何内容回 `ERR`，且 LED 与计数状态不变
- 空行忽略；支持 `LF` 与 `CRLF` 两种行尾
- 每行最多 32 字符，超长整行丢弃并且**只报一次** `ERR`
- 按键去抖 20–50 ms，**按住不放只计一次**；每次有效按下主动上报 `BUTTON COUNT=<n> LED=<0|1>`
- **全程非阻塞**：主循环里不使用 `delay()`，因此按住按键的同时发 `STATUS` 也能立即响应

## 2. 所选方向

**电控硬件方向。**

## 3. 目录结构

```
esp32-serial-led/
├── README.md                      本文件：项目说明与复现步骤
├── .gitignore                     不纳入版本管理的文件清单
├── docs/
│   ├── requirements.md            需求拆解与验收条件
│   ├── qa.md                      项目问答（硬件选择、固件设计、调试取舍）
│   ├── wiring.md                  接线表、引脚选择理由、首次烧录检查清单
│   ├── test-log.md                测试记录：编译、烧录、功能验收、异常处理
│   ├── git-basics.md              Git 与 GitHub 的区别，工作区 / 提交 / 远程仓库
│   ├── git-commands.md            clone / pull / commit / push / revert 的适用场景
│   └── ai-log/
│       └── README.md              AI 协作记录（需求拆解 / 功能实现 / 核验修复）
├── assets/                        接线照片、原理图等静态素材
│   └── .gitkeep
└── firmware/
    └── esp32_led/                 固件工程入口（文件夹名与 .ino 同名）
        ├── esp32_led.ino          草图入口：只有 setup 与 loop
        ├── config.h               引脚、波特率、行长度、去抖时间等可调参数
        ├── led.h / led.cpp        LED 模块：引脚输出与开关状态
        ├── button.h / button.cpp  按键模块：去抖、计数、一次性按下事件
        └── cmd.h / cmd.cpp        串口模块：收行、解析命令、输出格式
```

### 固件分层

固件按职责拆成四个模块，依赖方向是单向的：

```
esp32_led.ino  ->  led / button / cmd
 cmd            ->  led / button
```

- `esp32_led.ino` 只做编排，不含具体逻辑
- `led` 与 `button` 互不认识，也不知道串口的存在
- `button` 对外只暴露「发生了一次按下」这个一次性事件，打印交给 `cmd`
- 每个模块的内部状态变量都加 `static`，外部只能通过头文件里的函数访问

> `firmware/esp32_led/esp32_led.ino` 的**文件夹名与文件名必须一致**，这是 Arduino IDE 的硬性要求，否则无法打开该草图。

## 4. 环境版本

| 项目 | 版本 / 型号 |
|---|---|
| 操作系统 | Windows 11 |
| Arduino IDE | **2.3.11** |
| 开发板核心包 | **esp32 by Espressif Systems 4.0.0** |
| 开发板 | ESP32-S3 开发板（排针已焊，板载两个 Type-C 口） |
| 模组标识 | **ESP32-S3-WROOM-1-N16R8**（16 MB Flash + 8 MB Octal PSRAM） |
| 串口驱动 | CH340（走板载 UART 口） |
| 串口参数 | 115200，8 数据位，1 停止位，无校验 |

## 5. 安装 / 编译步骤

1. 安装 **Arduino IDE 2.x**（本项目在 2.3.11 上验证）。
2. 打开 `File → Preferences`，在 **Additional boards manager URLs** 填入：
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. 打开左侧 **Boards Manager**，搜索 `esp32`，安装 **`esp32 by Espressif Systems`**（4.0.0）。
4. 在 `Tools` 菜单中设置：
   - **Board**: `esp32` → `ESP32S3 Dev Module`
   - **Flash Size**: `16MB (128Mb)`
   - **PSRAM**: `OPI PSRAM`
   - **USB CDC On Boot**: `Disabled`（使用板载 CH340 串口时必须如此）
   - **Upload Speed**: `921600`（若失败改为 `115200`）
5. 用 Arduino IDE 打开 `firmware/esp32_led/esp32_led.ino`。
6. 点击左上角 **✓（Verify）** 编译，确认无报错。

## 6. 启动 / 烧录步骤

1. 按 `docs/wiring.md` 完成 LED、电阻、按键与共地接线。
2. 用**支持数据传输的 Type-C 线**连接板子的 **CH340 口**（插另一个原生 USB 口会找不到串口）。
3. `Tools → Port` 选择新出现的串口（形如 `COM5`，而非蓝牙的 `COM3/COM4`）。
4. 点击 **→（Upload）** 烧录。若提示需要按住 BOOT，则按住 `BOOT` 再点烧录，出现 `Connecting...` 后松开。
5. 烧录完成后按一下板子的 `RST`。
6. 打开 **Serial Monitor**，波特率 `115200`，行尾选择 **Both NL & CR**。
7. 应看到 `READY`；依次发送 `ON` / `OFF` / `STATUS` / `RESET` 验证功能，按按键验证计数与上报。

完整的验证顺序见 `docs/wiring.md` 第八节。

## 7. 已知约束

- 板载 RGB 灯为 WS2812，**本项目不使用**，LED 必须外接普通直插 LED。
- GPIO26–GPIO37 已被 Flash 与 Octal PSRAM 占用，`GPIO43/44` 是串口本身，`GPIO0/3/45/46` 是 strapping 脚，均不可随意使用。本项目选用 `GPIO4`（LED）与 `GPIO5`（按键），理由见 `docs/wiring.md` 第五节。
- 不要照抄其它 ESP32-S3 板子的引脚表：同系列不同版本、不同厂家的板子，可用引脚并不相同。
