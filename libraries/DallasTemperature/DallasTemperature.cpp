#include "DallasTemperature.h"
#include "sim.h"

// Sensor 0 heisst "ds18b20", weitere "ds18b20_1", "ds18b20_2", ...
void DallasTemperature::sensorName(uint8_t index, char* out, size_t len)
{
	if (index == 0)
	{
		snprintf(out, len, "ds18b20");
	}
	else
	{
		snprintf(out, len, "ds18b20_%u", index);
	}
}

void DallasTemperature::begin(void)
{
	// ohne Eintrag in nodemcu-sim.json gibt es einen Sensor mit 25 Grad
	char name[24];
	sensorName(0, name, sizeof(name));
	sim::sensorRegister(name, "ds18b20", _wire ? _wire->pin() : -1, 25.0);
}

uint8_t DallasTemperature::getDeviceCount(void)
{
	uint8_t count = 0;
	for (uint8_t i = 0; i < sim::MAX_SENSORS; i++)
	{
		char name[24];
		sensorName(i, name, sizeof(name));
		double v;
		if (sim::sensorRead(name, &v))
		{
			count = i + 1;
		}
	}
	return count;
}

bool DallasTemperature::getAddress(uint8_t* addr, uint8_t index)
{
	if (index >= getDeviceCount())
	{
		return false;
	}
	addr[0] = DS18B20MODEL;
	addr[1] = 0x51;
	addr[2] = 0xD0;
	addr[3] = 0xC5;
	addr[4] = 0;
	addr[5] = 0;
	addr[6] = index;
	addr[7] = OneWire::crc8(addr, 7);
	return true;
}

bool DallasTemperature::isConnected(const uint8_t* addr)
{
	return readIndex(addr ? addr[6] : 0) > DEVICE_DISCONNECTED_C;
}

void DallasTemperature::requestTemperatures(void)
{
	if (_wait)
	{
		// echter Sensor braucht bei 12 Bit bis zu 750 ms
		delay(_resolution >= 12 ? 750 : (_resolution == 11 ? 375 : (_resolution == 10 ? 188 : 94)));
	}
}

float DallasTemperature::readIndex(uint8_t index)
{
	char name[24];
	sensorName(index, name, sizeof(name));
	double v;
	if (!sim::sensorRead(name, &v))
	{
		return DEVICE_DISCONNECTED_C;
	}
	// Aufloesung des DS18B20 nachbilden (12 Bit = 1/16 Grad)
	double step = _resolution >= 12 ? 0.0625 : (_resolution == 11 ? 0.125 : (_resolution == 10 ? 0.25 : 0.5));
	return (float) (floor(v / step + 0.5) * step);
}

int16_t DallasTemperature::getTemp(const uint8_t* addr)
{
	float c = getTempC(addr);
	return c <= DEVICE_DISCONNECTED_C ? DEVICE_DISCONNECTED_RAW : (int16_t) (c * 128.0f);
}

float DallasTemperature::getTempC(const uint8_t* addr)
{
	return readIndex(addr ? addr[6] : 0);
}

float DallasTemperature::getTempCByIndex(uint8_t index)
{
	return readIndex(index);
}
