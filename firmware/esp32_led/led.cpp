#include "led.h"
#include "config.h"

static bool s_on = false;

void led_init(void) {
    pinMode(PIN_LED, OUTPUT);
    led_set(false);
}

void led_set(bool on) {
    s_on = on;
    digitalWrite(PIN_LED, on ? HIGH : LOW);
}

bool led_is_on(void) { return s_on; }