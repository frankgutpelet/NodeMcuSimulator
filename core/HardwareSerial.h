#pragma once

#include "Stream.h"

#define SERIAL_8N1 0x1c
#define SERIAL_8N2 0x3c
#define SERIAL_8E1 0x1e
#define SERIAL_8O1 0x1f
#define SERIAL_7N1 0x18
enum SerialMode { SERIAL_FULL = 0, SERIAL_RX_ONLY = 1, SERIAL_TX_ONLY = 2 };

// Ausgabe geht auf die Konsole und in den Serial-Monitor der Oberflaeche
class HardwareSerial : public Stream
{
	public:
		constexpr HardwareSerial(int uart) : _uart(uart), _baud(0) {}

		void begin(unsigned long baud) { _baud = baud; }
		void begin(unsigned long baud, int config) { (void) config; _baud = baud; }
		void begin(unsigned long baud, int config, int mode) { (void) config; (void) mode; _baud = baud; }
		void begin(unsigned long baud, int config, int mode, int txPin) { (void) config; (void) mode; (void) txPin; _baud = baud; }
		void end() {}
		void swap() {}
		void setDebugOutput(bool) {}
		size_t setRxBufferSize(size_t size) { return size; }
		unsigned long baudRate() const { return _baud; }
		unsigned long detectBaudrate(time_t) { return _baud; }

		int available() override { return 0; }
		int peek() override { return -1; }
		int read() override { return -1; }
		int availableForWrite() override { return 256; }
		void flush() override;

		size_t write(uint8_t c) override;
		size_t write(const uint8_t* buffer, size_t size) override;
		using Print::write;

		operator bool() const { return true; }

	private:
		int _uart;
		unsigned long _baud;
};

extern HardwareSerial Serial;
extern HardwareSerial Serial1;
