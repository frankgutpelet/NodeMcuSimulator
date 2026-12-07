#include "ESP8266WiFi.h"
#include "sim.h"
#include "net.h"

ESP8266WiFiClass WiFi;

wl_status_t ESP8266WiFiClass::begin(const char* ssid, const char* passphrase, int32_t channel, const uint8_t* bssid, bool connect)
{
	(void) channel;
	(void) bssid;
	(void) connect;
	_ssid = ssid ? ssid : "";
	_psk = passphrase ? passphrase : "";
	_disconnected = false;
	if (_mode == WIFI_OFF)
	{
		_mode = WIFI_STA;
	}
	return status();
}

wl_status_t ESP8266WiFiClass::begin()
{
	_disconnected = false;
	return status();
}

bool ESP8266WiFiClass::disconnect(bool wifioff)
{
	_disconnected = true;
	if (wifioff)
	{
		_mode = WIFI_OFF;
	}
	return true;
}

int8_t ESP8266WiFiClass::waitForConnectResult(unsigned long timeoutLength)
{
	unsigned long start = millis();
	while (status() != WL_CONNECTED && millis() - start < timeoutLength)
	{
		delay(100);
	}
	return (int8_t) status();
}

wl_status_t ESP8266WiFiClass::status()
{
	if (_mode == WIFI_OFF || _mode == WIFI_AP || _disconnected)
	{
		return WL_DISCONNECTED;
	}
	return sim::wifiOn() ? WL_CONNECTED : WL_DISCONNECTED;
}

IPAddress ESP8266WiFiClass::localIP()
{
	return status() == WL_CONNECTED ? _ip : IPAddress();
}

uint8_t* ESP8266WiFiClass::macAddress(uint8_t* mac)
{
	uint32_t id = ESP.getChipId();
	mac[0] = 0x5C;
	mac[1] = 0xCF;
	mac[2] = 0x7F;
	mac[3] = (uint8_t) (id >> 16);
	mac[4] = (uint8_t) (id >> 8);
	mac[5] = (uint8_t) id;
	return mac;
}

String ESP8266WiFiClass::macAddress()
{
	uint8_t m[6];
	macAddress(m);
	char buf[20];
	snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
	return String(buf);
}

int ESP8266WiFiClass::hostByName(const char* host, IPAddress& result)
{
	return hostByName(host, result, 10000);
}

int ESP8266WiFiClass::hostByName(const char* host, IPAddress& result, uint32_t timeout_ms)
{
	(void) timeout_ms;
	if (result.fromString(host))
	{
		return 1;
	}
	if (status() != WL_CONNECTED)
	{
		return 0;
	}
	if (sim::config().offline && !net::isLocalHost(host))
	{
		return 0;
	}
	uint8_t ip[4];
	if (!net::resolve(host, ip))
	{
		return 0;
	}
	result = IPAddress(ip);
	return 1;
}

void ESP8266WiFiClass::printDiag(Print& dest)
{
	dest.println("Mode: STA (NodeMCU-Simulator)");
	dest.print("SSID: ");
	dest.println(_ssid);
}
