// Winsock-Implementierung von net.h (enthaelt bewusst kein Arduino.h)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "net.h"

static bool ensureWinsock()
{
	static bool ok = []()
	{
		WSADATA wsa;
		return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
	}();
	return ok;
}

namespace net
{
	static SOCKET S(Handle h) { return (SOCKET) h; }

	bool isLocalHost(const char* host)
	{
		if (!host)
		{
			return false;
		}
		if (_stricmp(host, "localhost") == 0)
		{
			return true;
		}
		return strncmp(host, "127.", 4) == 0;
	}

	bool isLocalIp(const uint8_t ip[4])
	{
		return ip[0] == 127;
	}

	bool resolve(const char* host, uint8_t ip[4])
	{
		if (!ensureWinsock() || !host || !*host)
		{
			return false;
		}
		addrinfo hints;
		memset(&hints, 0, sizeof(hints));
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_STREAM;
		addrinfo* res = NULL;
		if (getaddrinfo(host, NULL, &hints, &res) != 0 || !res)
		{
			return false;
		}
		sockaddr_in* sin = (sockaddr_in*) res->ai_addr;
		memcpy(ip, &sin->sin_addr, 4);
		freeaddrinfo(res);
		return true;
	}

	Handle listenTcp(uint16_t port, bool localOnly, int* errorCode)
	{
		if (!ensureWinsock())
		{
			return INVALID;
		}
		SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (s == INVALID_SOCKET)
		{
			if (errorCode) *errorCode = WSAGetLastError();
			return INVALID;
		}
		// verhindert, dass ein zweiter Simulator denselben Port still mitbenutzt
		BOOL excl = TRUE;
		setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*) &excl, sizeof(excl));
		sockaddr_in addr;
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr.s_addr = localOnly ? htonl(INADDR_LOOPBACK) : htonl(INADDR_ANY);
		if (bind(s, (sockaddr*) &addr, sizeof(addr)) != 0 || listen(s, 16) != 0)
		{
			if (errorCode) *errorCode = WSAGetLastError();
			closesocket(s);
			return INVALID;
		}
		return (Handle) s;
	}

	Handle accept(Handle listener, unsigned timeoutMs)
	{
		fd_set rd;
		FD_ZERO(&rd);
		FD_SET(S(listener), &rd);
		timeval tv;
		tv.tv_sec = timeoutMs / 1000;
		tv.tv_usec = (timeoutMs % 1000) * 1000;
		int r = select(0, &rd, NULL, NULL, &tv);
		if (r <= 0)
		{
			return INVALID;
		}
		SOCKET c = ::accept(S(listener), NULL, NULL);
		if (c == INVALID_SOCKET)
		{
			return INVALID;
		}
		u_long blocking = 0;
		ioctlsocket(c, FIONBIO, &blocking);
		return (Handle) c;
	}

	Handle connectTcp(const uint8_t ip[4], uint16_t port, unsigned timeoutMs)
	{
		if (!ensureWinsock())
		{
			return INVALID;
		}
		SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (s == INVALID_SOCKET)
		{
			return INVALID;
		}
		u_long nonblocking = 1;
		ioctlsocket(s, FIONBIO, &nonblocking);
		sockaddr_in addr;
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		memcpy(&addr.sin_addr, ip, 4);
		int r = ::connect(s, (sockaddr*) &addr, sizeof(addr));
		if (r != 0 && WSAGetLastError() != WSAEWOULDBLOCK)
		{
			closesocket(s);
			return INVALID;
		}
		if (r != 0)
		{
			fd_set wr, ex;
			FD_ZERO(&wr);
			FD_ZERO(&ex);
			FD_SET(s, &wr);
			FD_SET(s, &ex);
			timeval tv;
			tv.tv_sec = timeoutMs / 1000;
			tv.tv_usec = (timeoutMs % 1000) * 1000;
			r = select(0, NULL, &wr, &ex, &tv);
			if (r <= 0 || FD_ISSET(s, &ex) || !FD_ISSET(s, &wr))
			{
				closesocket(s);
				return INVALID;
			}
		}
		u_long blocking = 0;
		ioctlsocket(s, FIONBIO, &blocking);
		BOOL nodelay = TRUE;
		setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*) &nodelay, sizeof(nodelay));
		return (Handle) s;
	}

	int sendAll(Handle h, const void* data, size_t len)
	{
		const char* p = (const char*) data;
		size_t done = 0;
		while (done < len)
		{
			int chunk = (int) ((len - done) > 65536 ? 65536 : (len - done));
			int r = ::send(S(h), p + done, chunk, 0);
			if (r <= 0)
			{
				return -1;
			}
			done += r;
		}
		return (int) done;
	}

	int available(Handle h)
	{
		u_long n = 0;
		if (ioctlsocket(S(h), FIONREAD, &n) != 0)
		{
			return -1;
		}
		if (n > 0)
		{
			return (int) n;
		}
		// nichts da: pruefen, ob die Gegenseite geschlossen hat
		fd_set rd;
		FD_ZERO(&rd);
		FD_SET(S(h), &rd);
		timeval tv = {0, 0};
		int r = select(0, &rd, NULL, NULL, &tv);
		if (r < 0)
		{
			return -1;
		}
		if (r > 0)
		{
			char c;
			int p = ::recv(S(h), &c, 1, MSG_PEEK);
			if (p <= 0)
			{
				return -1;
			}
			return 1;
		}
		return 0;
	}

	int recv(Handle h, void* buf, size_t len, unsigned timeoutMs)
	{
		fd_set rd;
		FD_ZERO(&rd);
		FD_SET(S(h), &rd);
		timeval tv;
		tv.tv_sec = timeoutMs / 1000;
		tv.tv_usec = (timeoutMs % 1000) * 1000;
		int r = select(0, &rd, NULL, NULL, &tv);
		if (r < 0)
		{
			return -1;
		}
		if (r == 0)
		{
			return -2;
		}
		r = ::recv(S(h), (char*) buf, (int) len, 0);
		if (r < 0)
		{
			return -1;
		}
		return r;
	}

	int peek(Handle h)
	{
		if (available(h) <= 0)
		{
			return -1;
		}
		unsigned char c;
		int r = ::recv(S(h), (char*) &c, 1, MSG_PEEK);
		return r == 1 ? c : -1;
	}

	bool connected(Handle h)
	{
		return available(h) >= 0;
	}

	void setNoDelay(Handle h, bool on)
	{
		BOOL v = on ? TRUE : FALSE;
		setsockopt(S(h), IPPROTO_TCP, TCP_NODELAY, (const char*) &v, sizeof(v));
	}

	void close(Handle h)
	{
		if (h != INVALID)
		{
			shutdown(S(h), SD_SEND);
			closesocket(S(h));
		}
	}

	bool peerAddress(Handle h, uint8_t ip[4], uint16_t* port)
	{
		sockaddr_in a;
		int len = sizeof(a);
		if (getpeername(S(h), (sockaddr*) &a, &len) != 0)
		{
			return false;
		}
		memcpy(ip, &a.sin_addr, 4);
		if (port) *port = ntohs(a.sin_port);
		return true;
	}

	bool localAddress(Handle h, uint8_t ip[4], uint16_t* port)
	{
		sockaddr_in a;
		int len = sizeof(a);
		if (getsockname(S(h), (sockaddr*) &a, &len) != 0)
		{
			return false;
		}
		memcpy(ip, &a.sin_addr, 4);
		if (port) *port = ntohs(a.sin_port);
		return true;
	}
}

namespace platform
{
	void init()
	{
		SetConsoleOutputCP(CP_UTF8);
		timeBeginPeriod(1);
		ensureWinsock();
	}

	void sleepMs(unsigned ms)
	{
		Sleep(ms);
	}

	bool makeParentDirs(const char* filePath)
	{
		char buf[MAX_PATH * 2];
		strncpy(buf, filePath, sizeof(buf) - 1);
		buf[sizeof(buf) - 1] = 0;
		char* last = NULL;
		for (char* p = buf; *p; p++)
		{
			if (*p == '\\' || *p == '/')
			{
				last = p;
			}
		}
		if (!last)
		{
			return true;
		}
		*last = 0;
		for (char* p = buf + 1; *p; p++)
		{
			if ((*p == '\\' || *p == '/') && *(p - 1) != ':')
			{
				char c = *p;
				*p = 0;
				CreateDirectoryA(buf, NULL);
				*p = c;
			}
		}
		CreateDirectoryA(buf, NULL);
		DWORD a = GetFileAttributesA(buf);
		return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
	}

	void hardExit(int code)
	{
		fflush(stdout);
		fflush(stderr);
		ExitProcess((UINT) code);
	}
}
