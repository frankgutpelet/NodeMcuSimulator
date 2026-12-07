#pragma once

#include <Arduino.h>
#include "Server.h"
#include "WiFiClient.h"

class WiFiServer : public Server
{
	public:
		WiFiServer(uint16_t port) : _port(port) {}
		WiFiServer(IPAddress addr, uint16_t port) : _port(port) { (void) addr; }
		~WiFiServer() override { close(); }

		void begin() override;
		void begin(uint16_t port) { _port = port; begin(); }
		WiFiClient available(uint8_t* status = NULL);
		WiFiClient accept() { return available(); }
		bool hasClient();
		void close();
		void stop() { close(); }
		uint8_t status() { return _listener >= 0 ? 1 : 0; }
		void setNoDelay(bool nodelay) { (void) nodelay; }
		uint16_t port() const { return _port; }

		size_t write(uint8_t b) override { (void) b; return 0; }
		size_t write(const uint8_t* buf, size_t size) override { (void) buf; (void) size; return 0; }
		using Print::write;

		// Port, unter dem der PC lauscht (Port 80 des Sketches -> --web-port)
		static uint16_t hostPort(uint16_t port);

	private:
		uint16_t _port;
		long long _listener = -1;
		long long _pending = -1;
};
