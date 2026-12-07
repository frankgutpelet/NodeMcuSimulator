// NodeMCU-Simulator: Nachbau von Arduino.h (ESP8266-Core) fuer den PC
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>

#ifdef __cplusplus
#include <algorithm>
#include <cmath>
#include <functional>
#endif

#include "pgmspace.h"

typedef bool boolean;
typedef uint8_t byte;
typedef uint16_t word;

#define HIGH 0x1
#define LOW  0x0

#define INPUT             0x00
#define OUTPUT            0x01
#define INPUT_PULLUP      0x02
#define OUTPUT_OPEN_DRAIN 0x03
#define INPUT_PULLDOWN_16 0x04
#define WAKEUP_PULLUP     0x05
#define WAKEUP_PULLDOWN   0x07

#define CHANGE  0x03
#define FALLING 0x02
#define RISING  0x01
#define ONLOW   0x04
#define ONHIGH  0x05

#define LSBFIRST 0
#define MSBFIRST 1

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

#define PI          3.1415926535897932384626433832795
#define HALF_PI     1.5707963267948966192313216916398
#define TWO_PI      6.283185307179586476925286766559
#define DEG_TO_RAD  0.017453292519943295769236907684886
#define RAD_TO_DEG  57.295779513082320876798154814105
#define EULER       2.718281828459045235360287471352

// NodeMCU-Pins
static const uint8_t D0 = 16;
static const uint8_t D1 = 5;
static const uint8_t D2 = 4;
static const uint8_t D3 = 0;
static const uint8_t D4 = 2;
static const uint8_t D5 = 14;
static const uint8_t D6 = 12;
static const uint8_t D7 = 13;
static const uint8_t D8 = 15;
static const uint8_t D9 = 3;
static const uint8_t D10 = 1;
static const uint8_t RX = 3;
static const uint8_t TX = 1;
static const uint8_t A0 = 17;
static const uint8_t SDA = 4;
static const uint8_t SCL = 5;
static const uint8_t SS = 15;
static const uint8_t MOSI = 13;
static const uint8_t MISO = 12;
static const uint8_t SCK = 14;
#define LED_BUILTIN 2
#define BUILTIN_LED 2
#define NUM_DIGITAL_PINS 17
#define NUM_ANALOG_INPUTS 1

// ESP-Attribute haben auf dem PC keine Bedeutung
#define ICACHE_FLASH_ATTR
#define ICACHE_RAM_ATTR
#define IRAM_ATTR
#define ICACHE_RODATA_ATTR
#define STORE_ATTR
#define ESP8266_DMA_ATTR

#define digitalPinToInterrupt(p) (((p) < 16) ? (p) : -1)
#define NOT_AN_INTERRUPT -1
#define isFlashInterfacePin(p) ((p) >= 6 && (p) <= 11)

#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, bitvalue) ((bitvalue) ? bitSet(value, bit) : bitClear(value, bit))
#define bit(b) (1UL << (b))
#define _BV(b) (1UL << (b))

#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x) ((x) * (x))
#define _min(a, b) ((a) < (b) ? (a) : (b))
#define _max(a, b) ((a) > (b) ? (a) : (b))

#define interrupts()
#define noInterrupts()
#define clockCyclesPerMicrosecond() (F_CPU / 1000000L)

#ifndef F_CPU
#define F_CPU 80000000L
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
// file/line: Aufrufstelle, damit die Oberflaeche den Kommentar dort als Beschriftung zeigen kann
void pinMode(uint8_t pin, uint8_t mode, const char* file = __builtin_FILE(), int line = __builtin_LINE());
#else
void pinMode(uint8_t pin, uint8_t mode);
#endif
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void analogReference(uint8_t mode);
void analogWrite(uint8_t pin, int val);
void analogWriteFreq(uint32_t freq);
void analogWriteRange(uint32_t range);
void analogWriteResolution(int res);

unsigned long millis(void);
unsigned long micros(void);
uint64_t micros64(void);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
void yield(void);
void optimistic_yield(uint32_t interval_us);

void detachInterrupt(uint8_t pin);

unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout);
unsigned long pulseInLong(uint8_t pin, uint8_t state, unsigned long timeout);
void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val);
uint8_t shiftIn(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder);

char* dtostrf(double val, signed char width, unsigned char prec, char* s);
char* utoa(unsigned int value, char* result, int base);
size_t strlcpy(char* dst, const char* src, size_t size);
size_t strlcat(char* dst, const char* src, size_t size);

void setup(void);
void loop(void);

#ifdef __cplusplus
}  // extern "C"
#endif

#ifdef __cplusplus

using std::min;
using std::max;
using std::isinf;
using std::isnan;
using std::round;
using std::abs;

void attachInterrupt(uint8_t pin, std::function<void(void)> isr, int mode);
void attachInterruptArg(uint8_t pin, void (*isr)(void*), void* arg, int mode);

void tone(uint8_t pin, unsigned int frequency, unsigned long duration = 0);
void noTone(uint8_t pin);

long random(long howbig);
long random(long howsmall, long howbig);
void randomSeed(unsigned long seed);
long map(long x, long in_min, long in_max, long out_min, long out_max);

inline bool isAlphaNumeric(int c) { return isalnum(c) != 0; }
inline bool isAlpha(int c) { return isalpha(c) != 0; }
inline bool isAscii(int c) { return (c & ~0x7f) == 0; }
inline bool isWhitespace(int c) { return c == ' ' || c == '\t'; }
inline bool isControl(int c) { return iscntrl(c) != 0; }
inline bool isDigit(int c) { return isdigit(c) != 0; }
inline bool isGraph(int c) { return isgraph(c) != 0; }
inline bool isLowerCase(int c) { return islower(c) != 0; }
inline bool isPrintable(int c) { return isprint(c) != 0; }
inline bool isPunct(int c) { return ispunct(c) != 0; }
inline bool isSpace(int c) { return isspace(c) != 0; }
inline bool isUpperCase(int c) { return isupper(c) != 0; }
inline bool isHexadecimalDigit(int c) { return isxdigit(c) != 0; }
inline int toAscii(int c) { return c & 0x7f; }
inline int toLowerCase(int c) { return tolower(c); }
inline int toUpperCase(int c) { return toupper(c); }

#include "WString.h"
#include "Printable.h"
#include "Print.h"
#include "Stream.h"
#include "HardwareSerial.h"
#include "Esp.h"

#endif  // __cplusplus
