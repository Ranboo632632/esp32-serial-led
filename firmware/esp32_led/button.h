#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>

void     button_init(void);
void     button_poll(void);        // 每轮调用，内部去抖
bool     button_take_press(void);  // 取一次按下事件，取完自动清除
uint32_t button_count(void);
void     button_reset(void);

#endif