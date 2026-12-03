#include "config.h"
#include "led.h"
#include "button.h"
#include "cmd.h"

void setup()
{
    Serial.begin(SERIAL_BAUD);

    led_init();
    button_init();
    cmd_init();

    delay(SERIAL_SETTLE_MS);
    Serial.println("READY");
}

void loop()
{
    cmd_poll();

    button_poll();
    if (button_take_press()) {
        cmd_report_button(button_count(), led_is_on());
    }
}
