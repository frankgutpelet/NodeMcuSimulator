// NodeMCU-Simulator: mDNS ist eine leere Huelle
#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>

class MDNSResponder
{
	public:
		bool begin(const char* hostname) { (void) hostname; return true; }
		bool begin(const String& hostname) { return begin(hostname.c_str()); }
		bool begin(const char* hostname, IPAddress ip, uint32_t ttl = 120) { (void) ip; (void) ttl; return begin(hostname); }
		bool update() { return true; }
		bool close() { return true; }
		bool end() { return true; }
		void notifyAPChange() {}
		bool isRunning() { return true; }
		bool setHostname(const char* hostname) { (void) hostname; return true; }
		bool addService(const char* service, const char* proto, uint16_t port) { (void) service; (void) proto; (void) port; return true; }
		bool addService(const String& service, const String& proto, uint16_t port) { (void) service; (void) proto; (void) port; return true; }
		bool addServiceTxt(const char* name, const char* proto, const char* key, const char* value) { (void) name; (void) proto; (void) key; (void) value; return true; }
		void enableArduino(uint16_t port, bool auth = false) { (void) port; (void) auth; }
		int queryService(const char* service, const char* proto) { (void) service; (void) proto; return 0; }
		int queryService(const String& service, const String& proto) { (void) service; (void) proto; return 0; }
		String hostname(int i) { (void) i; return String(); }
		IPAddress IP(int i) { (void) i; return IPAddress(); }
		uint16_t port(int i) { (void) i; return 0; }
};

extern MDNSResponder MDNS;
