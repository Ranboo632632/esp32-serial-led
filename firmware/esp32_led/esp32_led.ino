#include "config.h"

/* ================= 全局状态 ================= */

// LED 与计数
static bool          ledOn    = false;
static unsigned long btnCount = 0;

// 命令行回显开关
static bool echoOn = (DEFAULT_ECHO != 0);

//串口行缓冲
static char    lineBuf[LINE_MAX + 1];   // +1 放 '\0'
static uint8_t lineLen      = 0;
static bool    lineOverflow = false;    // 指令过长，标记待丢弃

// 按键去抖
static bool          btnRawLast  = false;  //上一次读到的原始电平
static bool          btnStable   = false;  //去抖后认定的稳定状态 
static unsigned long btnChangeMs = 0;      //原始电平最近一次变化的时刻 

/* ================= 串口：收字符、攒行、执行 ================= */

static void endOfLine(void)
{
    // 过长行：整行丢弃，报一次 ERR 
    if (lineOverflow) {
        lineOverflow = false;
        lineLen      = 0;
        Serial.println("ERR");
        return;
    }

    // 空行：什么也不做
    if (lineLen == 0) {
        return;
    }

    lineBuf[lineLen] = '\0';

    //回显：ECHO ON 时先把收到的这一行原样打回去，再执行。
    if (echoOn) {
        Serial.print(">> ");
        Serial.println(lineBuf);
    }

    // 用 strcmp
    if (strcmp(lineBuf, "ON") == 0) {
        ledOn = true;
        digitalWrite(PIN_LED, HIGH);
        Serial.println("OK LED=1");
    } else if (strcmp(lineBuf, "OFF") == 0) {
        ledOn = false;
        digitalWrite(PIN_LED, LOW);
        Serial.println("OK LED=0");
    } else if (strcmp(lineBuf, "STATUS") == 0) {
        Serial.print("LED=");
        Serial.print(ledOn ? 1 : 0);
        Serial.print(" COUNT=");
        Serial.println(btnCount);
    } else if (strcmp(lineBuf, "RESET") == 0) {
        btnCount = 0;
        Serial.println("OK COUNT=0");
    } else if (strcmp(lineBuf, "ECHO ON") == 0) {
        echoOn = true;
        Serial.println("OK ECHO=1");
    } else if (strcmp(lineBuf, "ECHO OFF") == 0) {
        echoOn = false;
        Serial.println("OK ECHO=0");
    } else {
        // 非法命令：回 ERR
        Serial.println("ERR");
    }

    lineLen = 0;
}

//读完串口里此刻能读到的字节
static void pollSerial(void)
{
    while (Serial.available() > 0) {
        char c = (char)Serial.read();

        if (c == '\r' || c == '\n') {
            endOfLine();
        } else if (lineLen < LINE_MAX) {
            lineBuf[lineLen++] = c;
        } else {
            lineOverflow = true;
        }
    }
}

/* ================= 按键：去抖 + 只认一次 ================= */

static void pollButton(void)
{
    bool          raw = (digitalRead(PIN_BTN) == LOW);   // 上拉
    unsigned long now = millis();

    // 原始电平一变就重新计时
    if (raw != btnRawLast) {
        btnRawLast  = raw;
        btnChangeMs = now;
    }

    if ((now - btnChangeMs) >= DEBOUNCE_MS && raw != btnStable) {
        btnStable = raw;

        if (btnStable) {                 // 稳定按下才算一次
            btnCount++;
            Serial.print("BUTTON COUNT=");
            Serial.print(btnCount);
            Serial.print(" LED=");
            Serial.println(ledOn ? 1 : 0);
        }
    }
}

/* ================= 入口 ================= */

void setup()
{
    Serial.begin(SERIAL_BAUD);

    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);          // 上电默认熄灭 

    pinMode(PIN_BTN, INPUT_PULLUP);      // 内部上拉，按键另一端接 GND

    btnRawLast  = (digitalRead(PIN_BTN) == LOW);
    btnStable   = btnRawLast;
    btnChangeMs = millis();

    delay(SERIAL_SETTLE_MS);

    Serial.println("READY");
}

void loop()
{
    pollSerial();    // 收命令 
    pollButton();    // 查按键 
}
