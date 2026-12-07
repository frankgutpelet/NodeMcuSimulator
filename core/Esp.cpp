#include "Arduino.h"
#include "sim.h"
#include <thread>
#include <chrono>
#include <random>

EspClass ESP;

void EspClass::deepSleep(uint64_t time_us, RFMode mode)
{
	(void) mode;
	sim::log("ESP.deepSleep(%llu us): warte und starte dann neu", (unsigned long long) time_us);
	if (time_us > 0)
	{
		std::this_thread::sleep_for(std::chrono::microseconds(time_us));
	}
	sim::restart("deepSleep");
}

void EspClass::reset()
{
	sim::restart("ESP.reset()");
}

void EspClass::restart()
{
	sim::restart("ESP.restart()");
}

uint32_t EspClass::getFreeHeap()
{
	// grob wie ein ESP8266 mit WLAN und Webserver; schwankt leicht
	return 38000 + (millis() / 1000) % 512;
}

void EspClass::getHeapStats(uint32_t* hfree, uint16_t* hmax, uint8_t* hfrag)
{
	if (hfree) *hfree = getFreeHeap();
	if (hmax) *hmax = getMaxFreeBlockSize();
	if (hfrag) *hfrag = getHeapFragmentation();
}

String EspClass::getResetReason()
{
	return String(sim::restartCount() > 0 ? "Software/System restart" : "Power On");
}

String EspClass::getResetInfo()
{
	return String(sim::restartCount() > 0 ? "Reason: Software/System restart" : "Reason: Power On");
}

uint32_t EspClass::getCycleCount()
{
	return (uint32_t) (micros64() * 80);
}

uint32_t EspClass::random() const
{
	static std::mt19937 gen((unsigned) std::chrono::steady_clock::now().time_since_epoch().count());
	return (uint32_t) gen();
}
