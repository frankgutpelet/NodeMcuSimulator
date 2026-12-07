// NodeMCU-Simulator: ESP_EEPROM speichert in eine Datei
// (%LOCALAPPDATA%\nodemcu-sim\<projekt>\eeprom.bin, bleibt ueber Neustarts erhalten)
#pragma once

#include <Arduino.h>
#include <string.h>

#define EEPROM_SIM_MAX 4096

class EEPROMClass
{
	public:
		// nur POD-Mitglieder: EEPROM ist schon in globalen Konstruktoren des Sketches nutzbar
		void begin(size_t size);
		uint8_t read(int const address);
		void write(int const address, uint8_t const val);
		bool commit();
		bool commitReset();
		bool wipe();
		void end();
		uint8_t* getDataPtr() { _dirty = true; return _data; }
		const uint8_t* getConstDataPtr() const { return _data; }
		size_t length() { return _size; }
		int percentUsed() { return _size ? 25 : -1; }
		uint8_t& operator[](int const address) { _dirty = true; return _data[address]; }

		template <typename T>
		T& get(int const address, T& t)
		{
			if (address < 0 || address + sizeof(T) > _size)
			{
				return t;
			}
			memcpy((uint8_t*) &t, _data + address, sizeof(T));
			return t;
		}

		template <typename T>
		const T& put(int const address, const T& t)
		{
			if (address < 0 || address + sizeof(T) > _size)
			{
				return t;
			}
			if (memcmp(_data + address, (const uint8_t*) &t, sizeof(T)) != 0)
			{
				_dirty = true;
				memcpy(_data + address, (const uint8_t*) &t, sizeof(T));
			}
			return t;
		}

		uint8_t _data[EEPROM_SIM_MAX];
		size_t _size;
		size_t _fileSize;
		bool _dirty;
};

extern EEPROMClass EEPROM;
