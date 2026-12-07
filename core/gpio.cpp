// Pin-Tabelle: gemeinsam fuer Sketch (digitalRead/Write, ...) und Oberflaeche
#include "Arduino.h"
#include "sim.h"
#include <vector>

namespace sim
{
	static Pin g_pins[NUM_GPIO];
	static int g_analog = 512;
	static uint32_t g_pwmRange = 1023;   // ESP8266-Core 2.x
	static bool g_a0Used = false;

	std::recursive_mutex& mutex()
	{
		static std::recursive_mutex m;
		return m;
	}

	Pin* pins()
	{
		return g_pins;
	}

	int& analogValue()
	{
		return g_analog;
	}

	uint32_t& pwmRange()
	{
		return g_pwmRange;
	}

	bool& a0Used()
	{
		return g_a0Used;
	}

	int levelLocked(int gpio)
	{
		const Pin& p = g_pins[gpio];
		if (p.modeSet && (p.mode == OUTPUT || p.mode == OUTPUT_OPEN_DRAIN))
		{
			if (p.pwmOn)
			{
				return p.pwm > 0 ? HIGH : LOW;
			}
			if (p.mode == OUTPUT_OPEN_DRAIN && p.ext == EXT_LOW)
			{
				return LOW;
			}
			return p.out ? HIGH : LOW;
		}
		if (p.ext == EXT_HIGH)
		{
			return HIGH;
		}
		if (p.ext == EXT_LOW)
		{
			return LOW;
		}
		if (p.modeSet && p.mode == INPUT_PULLDOWN_16)
		{
			return LOW;
		}
		// offener Eingang: Taster haengen praktisch immer an einem Pull-up (intern oder extern).
		// D8 (GPIO15) hat auf dem NodeMCU-Board einen Pull-down.
		return gpio == 15 ? LOW : HIGH;
	}

	static void noteLevel(int gpio, int before)
	{
		Pin& p = g_pins[gpio];
		int after = levelLocked(gpio);
		if (after != before)
		{
			p.changed = millis();
			p.changes++;
			if (p.isrMode)
			{
				bool rising = (after == HIGH);
				if (p.isrMode == CHANGE || (p.isrMode == RISING && rising) || (p.isrMode == FALLING && !rising))
				{
					p.isrPending++;
				}
			}
		}
	}

	void setExternal(int gpio, uint8_t ext)
	{
		if (gpio < 0 || gpio >= NUM_GPIO)
		{
			return;
		}
		std::lock_guard<std::recursive_mutex> lock(mutex());
		int before = levelLocked(gpio);
		g_pins[gpio].ext = ext;
		noteLevel(gpio, before);
	}

	static std::function<void(void)>* isrTable()
	{
		static std::function<void(void)> table[NUM_GPIO];
		return table;
	}

	// Interrupts im Sketch-Thread ausfuehren (wird aus service() aufgerufen)
	void runPendingInterrupts()
	{
		for (int i = 0; i < NUM_GPIO; i++)
		{
			uint32_t pending;
			std::function<void(void)> fn;
			{
				std::lock_guard<std::recursive_mutex> lock(mutex());
				pending = g_pins[i].isrPending;
				g_pins[i].isrPending = 0;
				if (pending)
				{
					fn = isrTable()[i];
				}
			}
			while (pending-- && fn)
			{
				fn();
			}
		}
	}

	void serviceTones()
	{
		std::lock_guard<std::recursive_mutex> lock(mutex());
		uint32_t now = millis();
		for (int i = 0; i < NUM_GPIO; i++)
		{
			Pin& p = g_pins[i];
			if (p.toneFreq && p.toneUntil && (int32_t) (now - p.toneUntil) >= 0)
			{
				int before = levelLocked(i);
				p.toneFreq = 0;
				p.toneUntil = 0;
				p.out = LOW;
				noteLevel(i, before);
			}
		}
	}
}

using namespace sim;

static bool validPin(uint8_t pin)
{
	return pin < NUM_GPIO;
}

extern "C" void pinMode(uint8_t pin, uint8_t mode, const char* file, int line)
{
	if (pin == A0)
	{
		a0Used() = true;
		return;
	}
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	int before = levelLocked(pin);
	Pin& p = g_pins[pin];
	p.used = true;
	p.modeSet = true;
	p.mode = mode;
	p.srcFile = file;   // String-Literal aus __builtin_FILE(), lebt bis Programmende
	p.srcLine = line;
	if (mode != OUTPUT && mode != OUTPUT_OPEN_DRAIN)
	{
		p.pwmOn = false;
	}
	noteLevel(pin, before);
}

extern "C" void digitalWrite(uint8_t pin, uint8_t val)
{
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	int before = levelLocked(pin);
	Pin& p = g_pins[pin];
	p.used = true;
	p.pwmOn = false;
	p.toneFreq = 0;
	p.out = val ? HIGH : LOW;
	noteLevel(pin, before);
}

extern "C" int digitalRead(uint8_t pin)
{
	if (!validPin(pin))
	{
		return LOW;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	g_pins[pin].used = true;
	return levelLocked(pin);
}

extern "C" int analogRead(uint8_t pin)
{
	(void) pin;   // der ESP8266 hat nur A0
	std::lock_guard<std::recursive_mutex> lock(mutex());
	a0Used() = true;
	return g_analog;
}

extern "C" void analogReference(uint8_t mode)
{
	(void) mode;
}

extern "C" void analogWrite(uint8_t pin, int val)
{
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	int before = levelLocked(pin);
	Pin& p = g_pins[pin];
	p.used = true;
	// wie im Core: analogWrite schaltet den Pin auf Ausgang
	p.modeSet = true;
	p.mode = OUTPUT;
	if (val < 0)
	{
		val = 0;
	}
	if ((uint32_t) val >= g_pwmRange)
	{
		p.pwmOn = false;
		p.out = HIGH;
	}
	else if (val == 0)
	{
		p.pwmOn = false;
		p.out = LOW;
	}
	else
	{
		p.pwmOn = true;
		p.pwm = val;
		p.changed = millis();
		p.changes++;
	}
	noteLevel(pin, before);
}

extern "C" void analogWriteFreq(uint32_t freq)
{
	(void) freq;
}

extern "C" void analogWriteRange(uint32_t range)
{
	if (range > 0)
	{
		g_pwmRange = range;
	}
}

extern "C" void analogWriteResolution(int res)
{
	if (res > 0 && res <= 16)
	{
		g_pwmRange = (1u << res) - 1;
	}
}

void attachInterrupt(uint8_t pin, std::function<void(void)> isr, int mode)
{
	if (!validPin(pin) || pin == 16)
	{
		return;   // GPIO16 hat keinen Interrupt
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	g_pins[pin].used = true;
	g_pins[pin].isrMode = mode;
	g_pins[pin].isrPending = 0;
	isrTable()[pin] = isr;
}

void attachInterruptArg(uint8_t pin, void (*isr)(void*), void* arg, int mode)
{
	attachInterrupt(pin, [isr, arg]() { isr(arg); }, mode);
}

extern "C" void detachInterrupt(uint8_t pin)
{
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	g_pins[pin].isrMode = 0;
	g_pins[pin].isrPending = 0;
	isrTable()[pin] = nullptr;
}

void tone(uint8_t pin, unsigned int frequency, unsigned long duration)
{
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	int before = levelLocked(pin);
	Pin& p = g_pins[pin];
	p.used = true;
	p.modeSet = true;
	p.mode = OUTPUT;
	p.pwmOn = false;
	p.out = frequency ? HIGH : LOW;
	p.toneFreq = frequency;
	p.toneUntil = duration ? (uint32_t) (millis() + duration) | 1 : 0;
	noteLevel(pin, before);
}

void noTone(uint8_t pin)
{
	if (!validPin(pin))
	{
		return;
	}
	std::lock_guard<std::recursive_mutex> lock(mutex());
	int before = levelLocked(pin);
	Pin& p = g_pins[pin];
	p.toneFreq = 0;
	p.toneUntil = 0;
	p.out = LOW;
	noteLevel(pin, before);
}

extern "C" unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout)
{
	(void) pin;
	(void) state;
	(void) timeout;
	return 0;
}

extern "C" unsigned long pulseInLong(uint8_t pin, uint8_t state, unsigned long timeout)
{
	return pulseIn(pin, state, timeout);
}

extern "C" void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val)
{
	for (uint8_t i = 0; i < 8; i++)
	{
		uint8_t b = (bitOrder == LSBFIRST) ? (val >> i) & 1 : (val >> (7 - i)) & 1;
		digitalWrite(dataPin, b);
		digitalWrite(clockPin, HIGH);
		digitalWrite(clockPin, LOW);
	}
}

extern "C" uint8_t shiftIn(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder)
{
	uint8_t value = 0;
	for (uint8_t i = 0; i < 8; i++)
	{
		digitalWrite(clockPin, HIGH);
		uint8_t b = (uint8_t) digitalRead(dataPin);
		value |= (bitOrder == LSBFIRST) ? (b << i) : (b << (7 - i));
		digitalWrite(clockPin, LOW);
	}
	return value;
}
