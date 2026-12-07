// NodeMCU-Simulator: OneWire ist eine leere Huelle; DallasTemperature liefert die Werte der Oberflaeche
#pragma once

#include <Arduino.h>

class OneWire
{
	public:
		OneWire() : _pin(-1) {}
		OneWire(uint8_t pin) : _pin(pin) { (void) 0; }
		void begin(uint8_t pin) { _pin = pin; }
		uint8_t reset(void) { return 1; }
		void select(const uint8_t rom[8]) { (void) rom; }
		void skip(void) {}
		void write(uint8_t v, uint8_t power = 0) { (void) v; (void) power; }
		void write_bytes(const uint8_t* buf, uint16_t count, bool power = 0) { (void) buf; (void) count; (void) power; }
		uint8_t read(void) { return 0xff; }
		void read_bytes(uint8_t* buf, uint16_t count) { memset(buf, 0xff, count); }
		void write_bit(uint8_t v) { (void) v; }
		uint8_t read_bit(void) { return 1; }
		void depower(void) {}
		void reset_search() {}
		void target_search(uint8_t family_code) { (void) family_code; }
		bool search(uint8_t* newAddr, bool search_mode = true) { (void) newAddr; (void) search_mode; return false; }
		static uint8_t crc8(const uint8_t* addr, uint8_t len);
		int pin() const { return _pin; }

	private:
		int _pin;
};
