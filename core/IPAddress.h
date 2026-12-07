#pragma once

#include <stdint.h>
#include "Printable.h"
#include "WString.h"

class IPAddress : public Printable
{
	public:
		constexpr IPAddress() : b{0, 0, 0, 0} {}
		constexpr IPAddress(uint8_t a0, uint8_t a1, uint8_t a2, uint8_t a3) : b{a0, a1, a2, a3} {}
		// Adresse in Netzwerk-Byte-Reihenfolge wie im ESP-Core (erstes Oktett = niedrigstes Byte)
		constexpr IPAddress(uint32_t address) : b{(uint8_t) address, (uint8_t) (address >> 8), (uint8_t) (address >> 16), (uint8_t) (address >> 24)} {}
		IPAddress(const uint8_t* address) : b{address[0], address[1], address[2], address[3]} {}

		bool fromString(const char* address);
		bool fromString(const String& address) { return fromString(address.c_str()); }

		operator uint32_t() const { return (uint32_t) b[0] | ((uint32_t) b[1] << 8) | ((uint32_t) b[2] << 16) | ((uint32_t) b[3] << 24); }
		uint32_t v4() const { return (uint32_t) *this; }
		bool operator==(const IPAddress& o) const { return (uint32_t) *this == (uint32_t) o; }
		bool operator!=(const IPAddress& o) const { return !(*this == o); }
		bool operator==(uint32_t addr) const { return (uint32_t) *this == addr; }
		bool operator==(const uint8_t* addr) const { return b[0] == addr[0] && b[1] == addr[1] && b[2] == addr[2] && b[3] == addr[3]; }
		uint8_t operator[](int index) const { return b[index & 3]; }
		uint8_t& operator[](int index) { return b[index & 3]; }
		IPAddress& operator=(uint32_t address) { *this = IPAddress(address); return *this; }

		bool isSet() const { return (uint32_t) *this != 0; }
		bool isV4() const { return true; }
		bool isV6() const { return false; }
		String toString() const;
		size_t printTo(Print& p) const override;

		const uint8_t* raw() const { return b; }

	private:
		uint8_t b[4];
};

extern const IPAddress INADDR_NONE_SIM;
#ifndef INADDR_NONE
#define INADDR_NONE INADDR_NONE_SIM
#endif
#define IPADDR_NONE ((uint32_t) 0xffffffffUL)
