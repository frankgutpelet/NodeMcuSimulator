#pragma once

#include <stdint.h>
#include "WString.h"

enum RFMode { RF_DEFAULT = 0, RF_CAL = 1, RF_NO_CAL = 2, RF_DISABLED = 4 };
enum FlashMode_t { FM_QIO = 0, FM_QOUT = 1, FM_DIO = 2, FM_DOUT = 3, FM_UNKNOWN = 0xff };

// Chip-ID des Simulators (unterscheidet sich vom echten Geraet, damit z.B. die MQTT-Client-ID nicht kollidiert)
#define NODEMCU_SIM_CHIP_ID 0x51D0C5u

class EspClass
{
	public:
		void wdtEnable(uint32_t timeout_ms = 0) { (void) timeout_ms; }
		void wdtDisable() {}
		void wdtFeed() {}

		void deepSleep(uint64_t time_us, RFMode mode = RF_DEFAULT);
		void deepSleepInstant(uint64_t time_us, RFMode mode = RF_DEFAULT) { deepSleep(time_us, mode); }
		uint64_t deepSleepMax() { return 12000000000ULL; }

		[[noreturn]] void reset();
		[[noreturn]] void restart();

		uint16_t getVcc() { return 3300; }
		uint32_t getChipId() { return NODEMCU_SIM_CHIP_ID; }
		uint32_t getFreeHeap();
		uint16_t getMaxFreeBlockSize() { return 30000; }
		uint8_t getHeapFragmentation() { return 5; }
		void getHeapStats(uint32_t* hfree, uint16_t* hmax, uint8_t* hfrag);
		uint32_t getFreeContStack() { return 3000; }
		void resetFreeContStack() {}

		const char* getSdkVersion() { return "2.2.2-dev(nodemcu-sim)"; }
		String getCoreVersion() { return String("nodemcu-sim"); }
		String getFullVersion() { return String("SDK:2.2.2-dev(nodemcu-sim)/Core:nodemcu-sim"); }
		uint8_t getBootVersion() { return 31; }
		uint8_t getBootMode() { return 1; }
		uint8_t getCpuFreqMHz() { return 80; }

		uint32_t getFlashChipId() { return 0x1640ef; }
		uint8_t getFlashChipVendorId() { return 0xef; }
		uint32_t getFlashChipRealSize() { return 4 * 1024 * 1024; }
		uint32_t getFlashChipSize() { return 4 * 1024 * 1024; }
		uint32_t getFlashChipSpeed() { return 40000000; }
		FlashMode_t getFlashChipMode() { return FM_DIO; }
		uint32_t getFlashChipSizeByChipId() { return 4 * 1024 * 1024; }
		bool checkFlashConfig(bool needsEquals = false) { (void) needsEquals; return true; }

		String getResetReason();
		String getResetInfo();

		uint32_t getSketchSize() { return 400000; }
		String getSketchMD5() { return String("00000000000000000000000000000000"); }
		uint32_t getFreeSketchSpace() { return 1000000; }
		uint32_t getCycleCount();
		bool eraseConfig() { return true; }
		uint32_t random() const;
};

extern EspClass ESP;
