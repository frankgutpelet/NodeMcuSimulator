// NodeMCU-Simulator: WLAN gilt als verbunden; die Oberflaeche kann einen Ausfall simulieren
#pragma once

#include <Arduino.h>
#include "IPAddress.h"
#include "WiFiClient.h"
#include "WiFiServer.h"

typedef enum
{
	WL_NO_SHIELD = 255,
	WL_IDLE_STATUS = 0,
	WL_NO_SSID_AVAIL = 1,
	WL_SCAN_COMPLETED = 2,
	WL_CONNECTED = 3,
	WL_CONNECT_FAILED = 4,
	WL_CONNECTION_LOST = 5,
	WL_WRONG_PASSWORD = 6,
	WL_DISCONNECTED = 7
} wl_status_t;

typedef enum WiFiMode
{
	WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3,
	WIFI_SHUTDOWN = 4, WIFI_RESUME = 8
} WiFiMode_t;

typedef enum WiFiSleepType
{
	WIFI_NONE_SLEEP = 0, WIFI_LIGHT_SLEEP = 1, WIFI_MODEM_SLEEP = 2
} WiFiSleepType_t;

typedef enum WiFiPhyMode
{
	WIFI_PHY_MODE_11B = 1, WIFI_PHY_MODE_11G = 2, WIFI_PHY_MODE_11N = 3
} WiFiPhyMode_t;

class ESP8266WiFiClass
{
	public:
		bool mode(WiFiMode_t m) { _mode = m; return true; }
		WiFiMode_t getMode() { return _mode; }
		bool enableSTA(bool enable) { _mode = enable ? WIFI_STA : WIFI_OFF; return true; }
		bool enableAP(bool enable) { (void) enable; return true; }
		bool forceSleepBegin(uint32_t sleepUs = 0) { (void) sleepUs; return true; }
		bool forceSleepWake() { return true; }

		wl_status_t begin(const char* ssid, const char* passphrase = NULL, int32_t channel = 0, const uint8_t* bssid = NULL, bool connect = true);
		wl_status_t begin(const String& ssid, const String& passphrase = String(), int32_t channel = 0, const uint8_t* bssid = NULL, bool connect = true)
		{
			return begin(ssid.c_str(), passphrase.c_str(), channel, bssid, connect);
		}
		wl_status_t begin();
		bool config(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dns1 = IPAddress(), IPAddress dns2 = IPAddress())
		{
			(void) gateway; (void) subnet; (void) dns1; (void) dns2;
			_ip = local_ip;
			return true;
		}
		bool reconnect() { return true; }
		bool disconnect(bool wifioff = false);
		bool isConnected() { return status() == WL_CONNECTED; }
		bool setAutoConnect(bool autoConnect) { (void) autoConnect; return true; }
		bool getAutoConnect() { return true; }
		bool setAutoReconnect(bool autoReconnect) { (void) autoReconnect; return true; }
		bool getAutoReconnect() { return true; }
		void persistent(bool persistent) { (void) persistent; }
		bool getPersistent() { return true; }
		int8_t waitForConnectResult(unsigned long timeoutLength = 60000);
		bool setSleepMode(WiFiSleepType_t type, uint8_t listenInterval = 0) { (void) type; (void) listenInterval; return true; }
		WiFiSleepType_t getSleepMode() { return WIFI_NONE_SLEEP; }
		bool setPhyMode(WiFiPhyMode_t mode) { (void) mode; return true; }
		void setOutputPower(float dBm) { (void) dBm; }

		wl_status_t status();
		IPAddress localIP();
		IPAddress subnetMask() { return IPAddress(255, 255, 255, 0); }
		IPAddress gatewayIP() { return IPAddress(127, 0, 0, 1); }
		IPAddress dnsIP(uint8_t dns_no = 0) { (void) dns_no; return IPAddress(127, 0, 0, 1); }
		uint8_t* macAddress(uint8_t* mac);
		String macAddress();
		String SSID() const { return _ssid; }
		String psk() const { return _psk; }
		uint8_t* BSSID() { static uint8_t b[6] = {0x02, 0, 0, 0, 0, 1}; return b; }
		String BSSIDstr() { return String("02:00:00:00:00:01"); }
		int32_t RSSI() { return status() == WL_CONNECTED ? -55 : 31; }
		int32_t channel() { return 6; }

		String hostname() { return _hostname; }
		bool hostname(const char* name) { _hostname = name; return true; }
		bool hostname(const String& name) { _hostname = name; return true; }

		int hostByName(const char* host, IPAddress& result);
		int hostByName(const char* host, IPAddress& result, uint32_t timeout_ms);

		IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
		bool softAP(const char* ssid, const char* psk = NULL, int channel = 1, int ssid_hidden = 0, int max_connection = 4)
		{
			(void) ssid; (void) psk; (void) channel; (void) ssid_hidden; (void) max_connection;
			return true;
		}
		bool softAPConfig(IPAddress local_ip, IPAddress gateway, IPAddress subnet) { (void) local_ip; (void) gateway; (void) subnet; return true; }
		bool softAPdisconnect(bool wifioff = false) { (void) wifioff; return true; }
		uint8_t softAPgetStationNum() { return 0; }

		int8_t scanNetworks(bool async = false, bool show_hidden = false) { (void) async; (void) show_hidden; return 1; }
		String SSID(uint8_t i) { (void) i; return _ssid.length() ? _ssid : String("SIM-WLAN"); }
		int32_t RSSI(uint8_t i) { (void) i; return -55; }
		void scanDelete() {}

		void printDiag(Print& dest);

	private:
		WiFiMode_t _mode = WIFI_STA;
		String _ssid;
		String _psk;
		String _hostname = String("ESP-SIM");
		IPAddress _ip = IPAddress(127, 0, 0, 1);
		bool _disconnected = false;
};

extern ESP8266WiFiClass WiFi;
