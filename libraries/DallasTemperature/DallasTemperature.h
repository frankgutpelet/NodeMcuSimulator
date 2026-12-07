// NodeMCU-Simulator: DallasTemperature liefert die Temperatur, die in der Oberflaeche eingestellt ist
#pragma once

#include <Arduino.h>
#include <OneWire.h>

#define DEVICE_DISCONNECTED_C -127
#define DEVICE_DISCONNECTED_F -196.6
#define DEVICE_DISCONNECTED_RAW -7040

#define DS18S20MODEL 0x10
#define DS18B20MODEL 0x28
#define DS1822MODEL  0x22
#define DS1825MODEL  0x3B
#define DS28EA00MODEL 0x42

typedef uint8_t DeviceAddress[8];

class DallasTemperature
{
	public:
		DallasTemperature() : _wire(nullptr) {}
		DallasTemperature(OneWire* wire) : _wire(wire) {}
		DallasTemperature(OneWire* wire, uint8_t pullupPin) : _wire(wire) { (void) pullupPin; }

		void setOneWire(OneWire* wire) { _wire = wire; }
		void begin(void);

		uint8_t getDeviceCount(void);
		uint8_t getDS18Count(void) { return getDeviceCount(); }
		bool validAddress(const uint8_t* addr) { (void) addr; return true; }
		bool validFamily(const uint8_t* addr) { (void) addr; return true; }
		bool getAddress(uint8_t* addr, uint8_t index);
		bool isConnected(const uint8_t* addr);

		uint8_t getResolution() { return _resolution; }
		void setResolution(uint8_t res) { _resolution = res; }
		uint8_t getResolution(const uint8_t* addr) { (void) addr; return _resolution; }
		bool setResolution(const uint8_t* addr, uint8_t res, bool skipGlobal = false) { (void) addr; (void) skipGlobal; _resolution = res; return true; }

		void setWaitForConversion(bool flag) { _wait = flag; }
		bool getWaitForConversion(void) { return _wait; }
		void setCheckForConversion(bool flag) { (void) flag; }
		bool getCheckForConversion(void) { return true; }
		bool isConversionComplete(void) { return true; }
		int16_t millisToWaitForConversion(uint8_t res) { (void) res; return 750; }
		bool isParasitePowerMode(void) { return false; }
		void setAutoSaveScratchPad(bool flag) { (void) flag; }

		void requestTemperatures(void);
		bool requestTemperaturesByAddress(const uint8_t* addr) { (void) addr; requestTemperatures(); return true; }
		bool requestTemperaturesByIndex(uint8_t index) { (void) index; requestTemperatures(); return true; }

		int16_t getTemp(const uint8_t* addr);
		float getTempC(const uint8_t* addr);
		float getTempF(const uint8_t* addr) { return toFahrenheit(getTempC(addr)); }
		float getTempCByIndex(uint8_t index);
		float getTempFByIndex(uint8_t index) { return toFahrenheit(getTempCByIndex(index)); }

		static float toFahrenheit(float celsius) { return celsius <= DEVICE_DISCONNECTED_C ? DEVICE_DISCONNECTED_F : celsius * 1.8f + 32.0f; }
		static float toCelsius(float fahrenheit) { return (fahrenheit - 32.0f) * 0.555555556f; }
		static float rawToCelsius(int32_t raw) { return raw <= DEVICE_DISCONNECTED_RAW ? DEVICE_DISCONNECTED_C : (float) raw * 0.0078125f; }

	private:
		static void sensorName(uint8_t index, char* out, size_t len);
		float readIndex(uint8_t index);

		OneWire* _wire;
		uint8_t _resolution = 12;
		bool _wait = true;
};
