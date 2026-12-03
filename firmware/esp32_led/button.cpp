#include "button.h"
#include "config.h"

static bool          s_rawLast  = false;
static bool          s_stable   = false;
static unsigned long s_changeMs = 0;
static uint32_t      s_count    = 0;
static bool          s_pressFlag = false;   // 新增：一次性事件标志

void button_init(void) {
    pinMode(PIN_BTN, INPUT_PULLUP);
    s_rawLast  = (digitalRead(PIN_BTN) == LOW);
    s_stable   = s_rawLast;
    s_changeMs = millis();
}

void button_poll(void)
{
    bool          raw = (digitalRead(PIN_BTN) == LOW);
    unsigned long now = millis();

    /* 原始电平一变就重新计时 */

    if (raw != s_rawLast) {
        s_rawLast  = raw;
        s_changeMs = now;
    }

    /* 稳定超过去抖时间，且与已认定状态不同，才更新 */
    if ((now - s_changeMs) >= DEBOUNCE_MS && raw != s_stable) {
        s_stable = raw;

        if (s_stable) {
            s_count++;
            s_pressFlag = true;
        }
    }
}


bool button_take_press(void) {       // 新增函数
    if (!s_pressFlag) return false;
    s_pressFlag = false;             // 取走就清掉，保证只报一次
    return true;
}

uint32_t button_count(void) { return s_count; }
void     button_reset(void) { s_count = 0; }