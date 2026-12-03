#ifndef CONFIG_H
#define CONFIG_H

/* ---------- 引脚 ---------- */
/*   GPIO0            BOOT 按键 / strapping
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
#define SERIAL_SETTLE_MS 300 
// 上电后给 USB 枚举留点时间，再打 READY 

#define CMD_LINE_MAX    32

/* ---------- 按键去抖 ---------- */
#define DEBOUNCE_MS 30

/* ---------- 回显 ---------- */
#define DEFAULT_ECHO 0

#endif /* CONFIG_H */
