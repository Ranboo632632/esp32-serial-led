/*
 * esp32_led.ino  ——  ESP32-S3 串口小灯 + 按键计数器（深蓝二轮 H3）
 *
 * 功能：
 *   串口 115200，收 4 条命令（区分大小写）：
 *     ON      -> 点亮外接 LED，回 "OK LED=1"
 *     OFF     -> 熄灭外接 LED，回 "OK LED=0"
 *     STATUS  -> 回 "LED=<0|1> COUNT=<n>"
 *     RESET   -> 计数清零，回 "OK COUNT=0"
 *   其它任何内容 -> "ERR"，且状态不变
 *
 *   按键每按下一次（按住不放只算一次），主动上报 "BUTTON COUNT=<n> LED=<0|1>"
 *
 * 三条硬约束（也是本题的考点）：
 *   1. 全程非阻塞 —— 主循环里没有一个 delay()，靠 millis() 判时。
 *      所以「按住按键的同时发 STATUS」也能立刻回。
 *   2. 行缓冲必须自己攒 —— 串口是一字节一字节来的，不攒成行就没法比对命令。
 *      超过 32 字符整行丢弃，并且只在行尾报一次 ERR（不是每多一个字符报一次）。
 *   3. 按键只认「稳定后的下降沿」—— 电平一变就开始计时，稳定 30 ms 才认，
 *      认完之后一直按住也不会再计数，松开才复位。
 */
#include "config.h"

/* ================= 全局状态 ================= */

/* LED 与计数 */
static bool          ledOn    = false;
static unsigned long btnCount = 0;

/* 命令行回显开关（ECHO ON / ECHO OFF 切换，上电取 DEFAULT_ECHO） */
static bool echoOn = (DEFAULT_ECHO != 0);

/* 串口行缓冲 */
static char    lineBuf[LINE_MAX + 1];   /* +1 放 '\0' */
static uint8_t lineLen      = 0;
static bool    lineOverflow = false;    /* 本行已经超长，标记待丢弃 */

/* 按键去抖 */
static bool          btnRawLast  = false;  /* 上一次读到的原始电平（true = 按下） */
static bool          btnStable   = false;  /* 去抖后认定的稳定状态 */
static unsigned long btnChangeMs = 0;      /* 原始电平最近一次变化的时刻 */

/* ================= 串口：收字符、攒行、执行 ================= */

/*
 * 一行结束（遇到 '\r' 或 '\n'）时调用。
 * CRLF 会连续来两个结束符，第二个进来时 lineLen == 0，被当成空行忽略。
 */
static void endOfLine(void)
{
    /* 超长行：整行丢弃，只报一次 ERR */
    if (lineOverflow) {
        lineOverflow = false;
        lineLen      = 0;
        Serial.println("ERR");
        return;
    }

    /* 空行：什么也不做（题目要求忽略空行） */
    if (lineLen == 0) {
        return;
    }

    lineBuf[lineLen] = '\0';

    /*
     * 回显：ECHO ON 时先把收到的这一行原样打回去，再执行。
     * 回显是 G2 加的功能，默认关闭（DEFAULT_ECHO 0），
     * 所以 H3 要求的四条命令响应格式完全不受影响。
     */
    if (echoOn) {
        Serial.print(">> ");
        Serial.println(lineBuf);
    }


    /*
     * 用 strcmp 而不是 strcasecmp —— 题目要求区分大小写，
     * 所以 "on" / "On" / "oN" 都必须落到最后的 ERR 分支。
     */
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
        /* 非法命令：回 ERR，但 ledOn 与 btnCount 都不动 */
        Serial.println("ERR");
    }

    lineLen = 0;
}

/*
 * 把串口里此刻能读到的字节全部读完。
 * 一次只读 available() 个，读完立刻返回 —— 不等待，不阻塞。
 */
static void pollSerial(void)
{
    while (Serial.available() > 0) {
        char c = (char)Serial.read();

        if (c == '\r' || c == '\n') {
            endOfLine();
        } else if (lineLen < LINE_MAX) {
            lineBuf[lineLen++] = c;
        } else {
            /*
             * 已经攒满 32 个字符还来 —— 说明这行超长。
             * 从这里起到行尾的字符全部丢掉，只置一个标志，
             * 等 endOfLine() 时统一报一次 ERR。
             */
            lineOverflow = true;
        }
    }
}

/* ================= 按键：去抖 + 只认一次 ================= */

static void pollButton(void)
{
    bool          raw = (digitalRead(PIN_BTN) == LOW);   /* 上拉接法，按下 = LOW */
    unsigned long now = millis();

    /* 原始电平一变就重新开始计时（抖动的每个毛刺都会刷新时间） */
    if (raw != btnRawLast) {
        btnRawLast  = raw;
        btnChangeMs = now;
    }

    /*
     * 只有「原始电平已经稳定超过 DEBOUNCE_MS」且「和已认定的状态不同」时，
     * 才更新 btnStable。
     *
     * 关键点：btnStable 只在这个分支里变。
     * 所以按住不放时 raw 一直是 true、btnStable 也已经是 true，
     * 条件 raw != btnStable 恒为假 —— 不会重复计数。
     * 松开后 btnStable 变回 false，下次按下才会再 +1。
     */
    if ((now - btnChangeMs) >= DEBOUNCE_MS && raw != btnStable) {
        btnStable = raw;

        if (btnStable) {                 /* 稳定按下才算一次 */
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
    digitalWrite(PIN_LED, LOW);          /* 上电默认熄灭 */

    pinMode(PIN_BTN, INPUT_PULLUP);      /* 内部上拉，按键另一端接 GND */

    /* 把当前电平当基准，避免上电瞬间被误判成一次按下 */
    btnRawLast  = (digitalRead(PIN_BTN) == LOW);
    btnStable   = btnRawLast;
    btnChangeMs = millis();

    /*
     * 给 USB 枚举留一点时间再打 READY，
     * 否则用原生 USB 口时可能前几个字节丢失。
     * 这是启动阶段的一次性等待，不属于主循环。
     */
    delay(SERIAL_SETTLE_MS);

    Serial.println("READY");
}

void loop()
{
    pollSerial();    /* 收命令 */
    pollButton();    /* 查按键 */

    /*
     * 这里故意什么都不放。
     * 没有 delay()、没有 while 等待 —— 循环转得飞快，
     * 所以串口响应和按键响应互不耽误。
     */
}
