#include "ESP8266WiFi.h"
#include "WiFiClient.h"
#include "sim.h"
#include "net.h"
#include <set>
#include <string>

struct WiFiClient::Conn
{
	net::Handle h = net::INVALID;
	~Conn() { net::close(h); }
};

WiFiClient::WiFiClient()
{
	_timeout = 5000;   // wie im ESP-Core
}

WiFiClient::WiFiClient(long long handle)
{
	_timeout = 5000;
	_conn = std::make_shared<Conn>();
	_conn->h = handle;
}

WiFiClient::~WiFiClient()
{
}

// Hinweis bei blockierten Zielen nur einmal pro Ziel ausgeben
static void reportBlocked(const std::string& target)
{
	static std::set<std::string> reported;
	if (reported.insert(target).second)
	{
		sim::log("offline: Verbindung zu %s blockiert", target.c_str());
	}
}

int WiFiClient::connect(IPAddress ip, uint16_t port)
{
	stop();
	if (WiFi.status() != WL_CONNECTED)
	{
		return 0;
	}
	uint8_t raw[4] = {ip[0], ip[1], ip[2], ip[3]};
	if (sim::config().offline && !net::isLocalIp(raw))
	{
		reportBlocked(std::string(ip.toString().c_str()) + ":" + std::to_string(port));
		return 0;
	}
	unsigned timeout = (unsigned) (_timeout ? _timeout : 5000);
	net::Handle h = net::connectTcp(raw, port, timeout);
	if (h == net::INVALID)
	{
		return 0;
	}
	_conn = std::make_shared<Conn>();
	_conn->h = h;
	net::setNoDelay(h, _noDelay);
	return 1;
}

int WiFiClient::connect(const char* host, uint16_t port)
{
	if (sim::config().offline && !net::isLocalHost(host))
	{
		IPAddress tmp;
		if (!tmp.fromString(host))
		{
			stop();
			reportBlocked(std::string(host) + ":" + std::to_string(port));
			return 0;
		}
	}
	IPAddress ip;
	if (!WiFi.hostByName(host, ip, (uint32_t) _timeout))
	{
		stop();
		return 0;
	}
	return connect(ip, port);
}

uint8_t WiFiClient::status()
{
	return connected() ? 4 /* ESTABLISHED */ : 0 /* CLOSED */;
}

size_t WiFiClient::write(uint8_t b)
{
	return write(&b, 1);
}

size_t WiFiClient::write(const uint8_t* buf, size_t size)
{
	if (!_conn || WiFi.status() != WL_CONNECTED)
	{
		return 0;
	}
	int n = net::sendAll(_conn->h, buf, size);
	if (n < 0)
	{
		stop();
		return 0;
	}
	return (size_t) n;
}

size_t WiFiClient::write(Stream& stream)
{
	size_t total = 0;
	uint8_t buf[256];
	size_t n;
	while ((n = stream.readBytes(buf, sizeof(buf))) > 0)
	{
		size_t w = write(buf, n);
		total += w;
		if (w < n)
		{
			break;
		}
	}
	return total;
}

int WiFiClient::available()
{
	if (!_conn)
	{
		return 0;
	}
	int n = net::available(_conn->h);
	return n < 0 ? 0 : n;
}

int WiFiClient::read()
{
	uint8_t b;
	return read(&b, 1) == 1 ? b : -1;
}

int WiFiClient::read(uint8_t* buf, size_t size)
{
	if (!_conn || size == 0)
	{
		return -1;
	}
	int avail = net::available(_conn->h);
	if (avail <= 0)
	{
		return -1;
	}
	if ((size_t) avail < size)
	{
		size = (size_t) avail;
	}
	int n = net::recv(_conn->h, buf, size, 0);
	return n > 0 ? n : -1;
}

int WiFiClient::peek()
{
	if (!_conn)
	{
		return -1;
	}
	return net::peek(_conn->h);
}

size_t WiFiClient::peekBytes(uint8_t* buffer, size_t length)
{
	(void) buffer;
	(void) length;
	return 0;
}

void WiFiClient::stop()
{
	_conn.reset();
}

uint8_t WiFiClient::connected()
{
	if (!_conn)
	{
		return 0;
	}
	if (WiFi.status() != WL_CONNECTED)
	{
		// WLAN-Ausfall: bestehende Verbindungen brechen ab
		stop();
		return 0;
	}
	if (net::available(_conn->h) < 0)
	{
		return 0;
	}
	return 1;
}

IPAddress WiFiClient::remoteIP()
{
	uint8_t ip[4] = {0, 0, 0, 0};
	if (_conn)
	{
		net::peerAddress(_conn->h, ip, NULL);
	}
	return IPAddress(ip);
}

uint16_t WiFiClient::remotePort()
{
	uint8_t ip[4];
	uint16_t port = 0;
	if (_conn)
	{
		net::peerAddress(_conn->h, ip, &port);
	}
	return port;
}

IPAddress WiFiClient::localIP()
{
	uint8_t ip[4] = {0, 0, 0, 0};
	if (_conn)
	{
		net::localAddress(_conn->h, ip, NULL);
	}
	return IPAddress(ip);
}

uint16_t WiFiClient::localPort()
{
	uint8_t ip[4];
	uint16_t port = 0;
	if (_conn)
	{
		net::localAddress(_conn->h, ip, &port);
	}
	return port;
}

void WiFiClient::setNoDelay(bool nodelay)
{
	_noDelay = nodelay;
	if (_conn)
	{
		net::setNoDelay(_conn->h, nodelay);
	}
}
