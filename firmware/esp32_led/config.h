/*
 * config.h  ——  ESP32-S3 串口小灯 + 按键计数器（H3）
 *
 * 只放「可能改」的东西：引脚、串口波特率、行长度、去抖时间。
 * 改板子或改接线时，只改这个文件，不用动 esp32_led.ino。
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------- 引脚 ---------- */
/*
 * 选 GPIO4 / GPIO5 的理由（避开所有被占用的脚）：
 *   GPIO0            BOOT 按键 / strapping
 *   GPIO3             strapping（JTAG 选择）
 *   GPIO19 / GPIO20  原生 USB 的 D- / D+
 *   GPIO26 ~ GPIO32  SPI Flash 与 PSRAM
 *   GPIO33 ~ GPIO37  Octal PSRAM 的额外数据线（N16R8 是 Octal，必须避开）
 *   GPIO38           板载 WS2812 RGB（DevKitC-1 v1.1）
 *   GPIO43 / GPIO44  UART0 的 TX / RX（就是串口本身）
 *   GPIO45 / GPIO46  strapping
 */
#define PIN_LED     4
#define PIN_BTN     5

/* ---------- 串口 ---------- */
#define SERIAL_BAUD 115200
#define SERIAL_SETTLE_MS 300   /* 上电后给 USB 枚举留点时间，再打 READY */

/* ---------- 行缓冲 ---------- */
/*
 * 题目规定每行不超过 32 字符，超长整行丢弃并只报一次 ERR。
 * 数组开 33 = 32 个字符 + 字符串结尾的 '\0'。
 */
#define LINE_MAX    32

/* ---------- 按键去抖 ---------- */
/* 题目要求 20 ~ 50 ms，取中间值 */
#define DEBOUNCE_MS 30

/* ---------- 回显 ---------- */
/*
 * 上电默认是否回显收到的命令行（1 = 开，0 = 关）。
 * 运行期间可以用 ECHO ON / ECHO OFF 命令随时切换。
 * 默认关：H3 要求的四条命令响应格式不受影响。
 */
#define DEFAULT_ECHO 0

#endif /* CONFIG_H */
