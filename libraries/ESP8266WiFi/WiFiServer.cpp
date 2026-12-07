#include "ESP8266WiFi.h"
#include "WiFiServer.h"
#include "sim.h"
#include "net.h"

uint16_t WiFiServer::hostPort(uint16_t port)
{
	return port == 80 ? (uint16_t) sim::config().webPort : port;
}

void WiFiServer::begin()
{
	close();
	int err = 0;
	uint16_t p = hostPort(_port);
	_listener = net::listenTcp(p, true, &err);
	if (_listener == net::INVALID)
	{
		sim::log("FEHLER: Port %u ist belegt (Fehler %d). Anderen Port mit --web-port waehlen.", p, err);
		sim::quit(2);
	}
}

bool WiFiServer::hasClient()
{
	if (_pending >= 0)
	{
		return true;
	}
	if (_listener < 0 || WiFi.status() != WL_CONNECTED)
	{
		return false;
	}
	_pending = net::accept(_listener, 0);
	return _pending >= 0;
}

WiFiClient WiFiServer::available(uint8_t* status)
{
	(void) status;
	if (hasClient())
	{
		long long h = _pending;
		_pending = -1;
		return WiFiClient(h);
	}
	return WiFiClient();
}

void WiFiServer::close()
{
	if (_pending >= 0)
	{
		net::close(_pending);
		_pending = -1;
	}
	if (_listener >= 0)
	{
		net::close(_listener);
		_listener = -1;
	}
}
