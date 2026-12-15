#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>

#include "wwvb.h"

// The carrier: a 20 kHz square wave on pin 9 (its 3rd harmonic is exactly 60 kHz).
// Pin 9 -> 220–330 ohm resistor -> wire loop -> GND. The LED mirrors it: on = HIGH, off = LOW.
static const int ANTENNA_PIN = 9;       // Timer1 output OC1A
static const int LED_PIN = LED_BUILTIN;

static const uint8_t RTC_ADDR = 0x68;   // DS3231 I2C address
static const int SQW_PIN = 2;           // DS3231 SQW -> D2 (one of the Uno's interrupt pins)

// A UTC date and time as stored in the DS3231.
struct RtcTime {
    int year, month, day;      // 2000–2099, 1–12, 1–31
    int hour, minute, second;  // 0–23, 0–59, 0–59
};

static char frame[61];

// Set by the SQW interrupt when a new RTC second starts. "volatile" = it changes outside
// normal program flow, so the compiler must re-read it every time instead of caching it.
static volatile bool newSecond = false;

// Interrupt: runs the instant SQW falls, i.e. when the RTC's seconds change. Keep it tiny.
static void on_sqw(void) { newSecond = true; }

static char line[40];               // text typed in the Serial Monitor
static int lineLen = 0;

// Returns how long the carrier stays low for this symbol, in ms.
static int low_ms(char symbol) {
    switch (symbol) {
        case '0': return 200;
        case '1': return 500;
        case 'M': return 800;
        default:  return 0;
    }
}

// Starts Timer1 toggling pin 9 at 40 kHz, which gives a 20 kHz square wave.
// CTC mode: the timer counts 0..OCR1A, then restarts and toggles the pin.
// Toggle rate = 16 MHz / (OCR1A + 1) = 16,000,000 / 400 = 40 kHz -> 20 kHz wave.
static void carrier_init(void) {
    pinMode(ANTENNA_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS10);   // CTC mode, no prescaler (16 MHz)
    OCR1A = 399;
    TCNT1 = 0;
}

// Power drop: disconnect the timer from pin 9 and hold it low (no field).
static void carrier_low(void) {
    TCCR1A &= ~(1 << COM1A0);
    digitalWrite(ANTENNA_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
}

// Full power: let the timer toggle pin 9 again.
static void carrier_high(void) {
    TCCR1A |= (1 << COM1A0);
    digitalWrite(LED_PIN, HIGH);
}

// BCD byte (e.g. 0x47) -> number (47): high 4 bits = tens, low 4 bits = ones.
static int bcd_to_dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }

// Number (47) -> BCD byte (0x47).
static uint8_t dec_to_bcd(int n) { return (uint8_t)(((n / 10) << 4) | (n % 10)); }

// Reads the 7 time registers (0x00–0x06) of the DS3231 into t.
static void rtc_read(RtcTime *t) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(0x00);                    // start at register 0 (seconds)
    Wire.endTransmission();

    Wire.requestFrom(RTC_ADDR, (uint8_t)7);
    t->second = bcd_to_dec(Wire.read() & 0x7F);
    t->minute = bcd_to_dec(Wire.read());
    t->hour   = bcd_to_dec(Wire.read() & 0x3F);   // 24-hour mode
    Wire.read();                                  // weekday: not needed
    t->day    = bcd_to_dec(Wire.read());
    t->month  = bcd_to_dec(Wire.read() & 0x1F);   // bit 7 = century flag, ignored
    t->year   = 2000 + bcd_to_dec(Wire.read());
}

// Writes t into the DS3231 time registers.
static void rtc_set(const RtcTime *t) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(0x00);                    // start at register 0
    Wire.write(dec_to_bcd(t->second));
    Wire.write(dec_to_bcd(t->minute));
    Wire.write(dec_to_bcd(t->hour));     // bit 6 = 0 -> 24-hour mode
    Wire.write(1);                       // weekday: not used, any value 1–7
    Wire.write(dec_to_bcd(t->day));
    Wire.write(dec_to_bcd(t->month));
    Wire.write(dec_to_bcd(t->year % 100));
    Wire.endTransmission();
}

// Switches the DS3231's SQW pin from alarm mode to a 1 Hz square wave (control register 0x0E = 0).
static void rtc_enable_1hz(void) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(0x0E);   // control register
    Wire.write(0x00);   // oscillator on, INTCN = 0 (square wave), RS2:RS1 = 00 (1 Hz)
    Wire.endTransmission();
}

// Handles a typed line "T 2026 12 14 23 59 30" (UTC) by setting the RTC.
static void handle_line(void) {
    RtcTime t;
    if (sscanf(line, "T %d %d %d %d %d %d",
               &t.year, &t.month, &t.day, &t.hour, &t.minute, &t.second) == 6) {
        rtc_set(&t);
        Serial.println("RTC set");
    } else {
        Serial.println("Format: T YYYY MM DD hh mm ss   (UTC)");
    }
}

// Collects characters from the Serial Monitor; runs handle_line() at the end of each line.
static void read_serial(void) {
    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (lineLen > 0) {
                line[lineLen] = '\0';
                handle_line();
                lineLen = 0;
            }
        } else if (lineLen < (int)sizeof(line) - 1) {
            line[lineLen++] = c;
        }
    }
}

// Runs once: set up the carrier, serial output, I2C and the SQW interrupt.
void setup() {
    carrier_init();
    carrier_high();
    Serial.begin(9600);
    Wire.begin();   // I2C on A4 (SDA) / A5 (SCL)

    rtc_enable_1hz();
    pinMode(SQW_PIN, INPUT_PULLUP);   // SQW can only pull low; the pull-up makes the high level
    attachInterrupt(digitalPinToInterrupt(SQW_PIN), on_sqw, FALLING);

    Serial.println("To set the clock, type: T YYYY MM DD hh mm ss   (UTC)");
}

// Runs forever: at each new RTC second, read the RTC, encode, and send that second's symbol.
void loop() {
    while (!newSecond) {   // wait for the SQW interrupt...
        read_serial();     // ...but keep listening for a "T ..." line
    }
    newSecond = false;

    RtcTime t;
    rtc_read(&t);

    wwvb_encode(t.year, day_of_year(t.year, t.month, t.day), t.hour, t.minute, 0, frame);
    char symbol = frame[t.second];

    carrier_low();
    unsigned long lowStart = millis();
    while (millis() - lowStart < (unsigned long)low_ms(symbol)) {   // like delay(), but...
        read_serial();                                              // ...a "T ..." line is handled at once
    }
    carrier_high();

    char out[32];
    snprintf(out, sizeof(out), "%04d-%02d-%02d %02d:%02d:%02d  %c",
             t.year, t.month, t.day, t.hour, t.minute, t.second, symbol);
    Serial.println(out);
}
