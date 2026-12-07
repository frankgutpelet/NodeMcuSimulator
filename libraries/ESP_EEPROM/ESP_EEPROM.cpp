#include "ESP_EEPROM.h"
#include "sim.h"
#include "net.h"

EEPROMClass EEPROM;   // ohne Konstruktor: vor allen globalen Objekten mit 0 initialisiert

// --reset-eeprom: vor dem ersten Lesen loeschen (globale Konstruktoren lesen schon vor main())
static bool g_resetChecked = false;

static void checkReset()
{
	if (g_resetChecked)
	{
		return;
	}
	g_resetChecked = true;
	if (sim::config().resetEeprom && remove(sim::config().eepromFile.c_str()) == 0)
	{
		sim::log("EEPROM geloescht (--reset-eeprom)");
	}
}

void EEPROMClass::begin(size_t size)
{
	checkReset();
	if (size > EEPROM_SIM_MAX)
	{
		sim::log("EEPROM.begin(%u): groesser als %u Byte, wird begrenzt", (unsigned) size, EEPROM_SIM_MAX);
		size = EEPROM_SIM_MAX;
	}
	// ein frisches Simulator-EEPROM enthaelt Nullen
	memset(_data, 0, sizeof(_data));
	_fileSize = 0;
	FILE* f = fopen(sim::config().eepromFile.c_str(), "rb");
	if (f)
	{
		_fileSize = fread(_data, 1, EEPROM_SIM_MAX, f);
		fclose(f);
	}
	_size = size;
	_dirty = false;
}

uint8_t EEPROMClass::read(int const address)
{
	if (address < 0 || (size_t) address >= _size)
	{
		return 0;
	}
	return _data[address];
}

void EEPROMClass::write(int const address, uint8_t const val)
{
	if (address < 0 || (size_t) address >= _size)
	{
		return;
	}
	if (_data[address] != val)
	{
		_data[address] = val;
		_dirty = true;
	}
}

bool EEPROMClass::commit()
{
	if (!_size)
	{
		return false;
	}
	if (!_dirty)
	{
		return true;
	}
	size_t len = _size > _fileSize ? _size : _fileSize;
	platform::makeParentDirs(sim::config().eepromFile.c_str());
	FILE* f = fopen(sim::config().eepromFile.c_str(), "wb");
	if (!f)
	{
		sim::log("EEPROM: Datei %s kann nicht geschrieben werden", sim::config().eepromFile.c_str());
		return false;
	}
	fwrite(_data, 1, len, f);
	fclose(f);
	_fileSize = len;
	_dirty = false;
	return true;
}

bool EEPROMClass::commitReset()
{
	return wipe();
}

bool EEPROMClass::wipe()
{
	memset(_data, 0, sizeof(_data));
	_fileSize = 0;
	_dirty = false;
	remove(sim::config().eepromFile.c_str());
	return true;
}

void EEPROMClass::end()
{
	_size = 0;
	_dirty = false;
}
