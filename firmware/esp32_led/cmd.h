#ifndef CMD_H
#define CMD_H

#include <Arduino.h>

void cmd_init(void);                                   // 上电初始化
void cmd_poll(void);                                   // 收字符、攒行、执行
void cmd_report_button(uint32_t count, bool ledOn);    // 按键事件上报

#endif