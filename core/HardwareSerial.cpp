#include "Arduino.h"
#include "sim.h"

// constexpr-Konstruktor: Serial ist schon vor allen globalen Konstruktoren nutzbar
HardwareSerial Serial(0);
HardwareSerial Serial1(1);

size_t HardwareSerial::write(uint8_t c)
{
	return write(&c, 1);
}

size_t HardwareSerial::write(const uint8_t* buffer, size_t size)
{
	if (_uart == 0)
	{
		sim::serialWrite((const char*) buffer, size);
	}
	return size;
}

void HardwareSerial::flush()
{
	fflush(stdout);
}
