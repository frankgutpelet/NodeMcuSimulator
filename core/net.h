// NodeMCU-Simulator: duenne Schicht ueber Winsock, damit kein windows.h in Arduino-Code gelangt
#pragma once

#include <stdint.h>
#include <stddef.h>

namespace net
{
	typedef long long Handle;
	const Handle INVALID = -1;

	bool resolve(const char* host, uint8_t ip[4]);
	bool isLocalHost(const char* host);
	bool isLocalIp(const uint8_t ip[4]);

	Handle listenTcp(uint16_t port, bool localOnly, int* errorCode);
	Handle accept(Handle listener, unsigned timeoutMs);    // INVALID, wenn niemand wartet
	Handle connectTcp(const uint8_t ip[4], uint16_t port, unsigned timeoutMs);

	int sendAll(Handle h, const void* data, size_t len);  // -1 bei Fehler
	int available(Handle h);                               // Bytes lesbar, -1 = Verbindung zu/Fehler
	int recv(Handle h, void* buf, size_t len, unsigned timeoutMs);   // 0 = zu, -1 = Fehler, -2 = Timeout
	int peek(Handle h);                                    // -1 = nichts da
	bool connected(Handle h);
	void setNoDelay(Handle h, bool on);
	void close(Handle h);
	bool peerAddress(Handle h, uint8_t ip[4], uint16_t* port);
	bool localAddress(Handle h, uint8_t ip[4], uint16_t* port);
}

namespace platform
{
	void init();                       // Konsole UTF-8, Timer-Aufloesung, Winsock
	void sleepMs(unsigned ms);
	bool makeParentDirs(const char* filePath);   // Ordner einer Datei anlegen
	[[noreturn]] void hardExit(int code);
}
