#ifndef LED_H
#define LED_H

#include <Arduino.h>

void led_init(void);
void led_set(bool on);
bool led_is_on(void);

#endif