// NodeMCU-Simulator: WiFiClient ueber echte TCP-Sockets
#pragma once

#include <Arduino.h>
#include <memory>
#include "Client.h"
#include "IPAddress.h"

class WiFiClient : public Client
{
	public:
		WiFiClient();
		~WiFiClient() override;
		WiFiClient(const WiFiClient& other) = default;
		WiFiClient& operator=(const WiFiClient& other) = default;

		uint8_t status();
		int connect(IPAddress ip, uint16_t port) override;
		int connect(const char* host, uint16_t port) override;
		int connect(const String& host, uint16_t port) { return connect(host.c_str(), port); }

		size_t write(uint8_t b) override;
		size_t write(const uint8_t* buf, size_t size) override;
		size_t write_P(PGM_P buf, size_t size) { return write((const uint8_t*) buf, size); }
		size_t write(Stream& stream);
		using Print::write;

		int available() override;
		int read() override;
		int read(uint8_t* buf, size_t size) override;
		int read(char* buf, size_t size) { return read((uint8_t*) buf, size); }
		int peek() override;
		size_t peekBytes(uint8_t* buffer, size_t length);
		void flush() override {}
		bool flush(unsigned int maxWaitMs) { (void) maxWaitMs; return true; }
		void stop() override;
		bool stop(unsigned int maxWaitMs) { (void) maxWaitMs; stop(); return true; }
		uint8_t connected() override;
		operator bool() override { return connected(); }

		IPAddress remoteIP();
		uint16_t remotePort();
		IPAddress localIP();
		uint16_t localPort();

		void setNoDelay(bool nodelay);
		bool getNoDelay() const { return _noDelay; }
		void keepAlive(uint16_t idle_sec = 7200, uint16_t intv_sec = 75, uint8_t count = 9) { (void) idle_sec; (void) intv_sec; (void) count; }
		void disableKeepAlive() {}

		static void stopAll() {}
		static void setDefaultNoDelay(bool noDelay) { (void) noDelay; }

		// intern: vom WiFiServer angenommene Verbindung
		explicit WiFiClient(long long handle);

	private:
		struct Conn;
		std::shared_ptr<Conn> _conn;
		bool _noDelay = true;
};
