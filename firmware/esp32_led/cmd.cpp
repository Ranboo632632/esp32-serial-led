#include "cmd.h"
#include "config.h"
#include "led.h"
#include "button.h"

/* ---------- 1. 内部状态 ---------- */
static char    lineBuf[CMD_LINE_MAX + 1];
static uint8_t lineLen      = 0;
static bool    lineOverflow = false;
static bool    echoOn       = false;

/* ---------- 2. 内部函数声明 ---------- */
static void pollSerial(void);
static void endOfLine(void);

/* ---------- 3. 对外接口 ---------- */
void cmd_init(void)
{
    lineLen      = 0;
    lineOverflow = false;
    echoOn       = (DEFAULT_ECHO != 0);
}

void cmd_poll(void)
{
    pollSerial();
}

void cmd_report_button(uint32_t count, bool ledOn)
{
    Serial.print("BUTTON COUNT=");
    Serial.print(count);
    Serial.print(" LED=");
    Serial.println(ledOn ? 1 : 0);
}

/* ---------- 4. 内部实现 ---------- */
static void pollSerial(void)
{
    while (Serial.available() > 0) {
        char c = (char)Serial.read();

        if (c == '\r' || c == '\n') {
            endOfLine();
        } else if (lineLen < CMD_LINE_MAX) {
            lineBuf[lineLen++] = c;
        } else {
            lineOverflow = true;
        }
    }
}
static void endOfLine(void)
{
    if (lineOverflow) {
        lineOverflow = false;
        lineLen      = 0;
        Serial.println("ERR");
        return;
    }

    if (lineLen == 0) {
        return;
    }

    lineBuf[lineLen] = '\0';

    if (echoOn) {
        Serial.print(">> ");
        Serial.println(lineBuf);
    }

    if (strcmp(lineBuf, "ON") == 0) {
        led_set(true);
        Serial.println("OK LED=1");
    } else if (strcmp(lineBuf, "OFF") == 0) {
        led_set(false);
        Serial.println("OK LED=0");
    } else if (strcmp(lineBuf, "STATUS") == 0) {
        Serial.print("LED=");
        Serial.print(led_is_on() ? 1 : 0);
        Serial.print(" COUNT=");
        Serial.println(button_count());
    } else if (strcmp(lineBuf, "RESET") == 0) {
        button_reset();
        Serial.println("OK COUNT=0");
    } else if (strcmp(lineBuf, "ECHO ON") == 0) {
        echoOn = true;
        Serial.println("OK ECHO=1");
    } else if (strcmp(lineBuf, "ECHO OFF") == 0) {
        echoOn = false;
        Serial.println("OK ECHO=0");
    } else {
        Serial.println("ERR");
    }

    lineLen = 0;
}