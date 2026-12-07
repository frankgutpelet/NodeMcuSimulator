#include "ESP8266WebServer.h"
#include "sim.h"
#include "net.h"

static const String EMPTY;

ESP8266WebServer::ESP8266WebServer(int port) : _port((uint16_t) port)
{
}

ESP8266WebServer::ESP8266WebServer(IPAddress addr, int port) : _port((uint16_t) port)
{
	(void) addr;
}

ESP8266WebServer::~ESP8266WebServer()
{
	close();
}

void ESP8266WebServer::begin()
{
	close();
	int err = 0;
	uint16_t p = WiFiServer::hostPort(_port);
	_listener = net::listenTcp(p, true, &err);
	if (_listener == net::INVALID)
	{
		sim::log("FEHLER: Port %u fuer das Webinterface ist belegt (Fehler %d). Anderen Port mit --web-port waehlen.", p, err);
		sim::quit(2);
	}
	if (_port != p)
	{
		sim::log("Webserver: Port %u des Sketches -> http://localhost:%u", _port, p);
	}
}

void ESP8266WebServer::begin(uint16_t port)
{
	_port = port;
	begin();
}

void ESP8266WebServer::close()
{
	if (_listener >= 0)
	{
		net::close(_listener);
		_listener = -1;
	}
}

void ESP8266WebServer::on(const String& uri, THandlerFunction handler)
{
	on(uri, HTTP_ANY, handler);
}

void ESP8266WebServer::on(const String& uri, HTTPMethod method, THandlerFunction fn)
{
	_routes.push_back(Route{uri, method, fn});
}

void ESP8266WebServer::on(const String& uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn)
{
	(void) ufn;
	on(uri, method, fn);
}

String ESP8266WebServer::urlDecode(const String& text)
{
	std::string out;
	const std::string& in = text.std();
	for (size_t i = 0; i < in.size(); i++)
	{
		char c = in[i];
		if (c == '+')
		{
			out += ' ';
		}
		else if (c == '%' && i + 2 < in.size() && isxdigit((unsigned char) in[i + 1]) && isxdigit((unsigned char) in[i + 2]))
		{
			char hex[3] = {in[i + 1], in[i + 2], 0};
			out += (char) strtol(hex, NULL, 16);
			i += 2;
		}
		else
		{
			out += c;
		}
	}
	return String(out);
}

String ESP8266WebServer::responseCodeToString(int code)
{
	switch (code)
	{
		case 100: return F("Continue");
		case 200: return F("OK");
		case 201: return F("Created");
		case 202: return F("Accepted");
		case 204: return F("No Content");
		case 301: return F("Moved Permanently");
		case 302: return F("Found");
		case 303: return F("See Other");
		case 304: return F("Not Modified");
		case 307: return F("Temporary Redirect");
		case 400: return F("Bad Request");
		case 401: return F("Unauthorized");
		case 403: return F("Forbidden");
		case 404: return F("Not Found");
		case 405: return F("Method Not Allowed");
		case 409: return F("Conflict");
		case 413: return F("Payload Too Large");
		case 500: return F("Internal Server Error");
		case 501: return F("Not Implemented");
		case 503: return F("Service Unavailable");
		default: return F("");
	}
}

void ESP8266WebServer::parseArgs(const String& data)
{
	const std::string& s = data.std();
	size_t p = 0;
	while (p < s.size())
	{
		size_t e = s.find('&', p);
		if (e == std::string::npos)
		{
			e = s.size();
		}
		std::string pair = s.substr(p, e - p);
		if (!pair.empty())
		{
			size_t eq = pair.find('=');
			KV kv;
			kv.key = urlDecode(String(pair.substr(0, eq)));
			kv.value = (eq == std::string::npos) ? String() : urlDecode(String(pair.substr(eq + 1)));
			_args.push_back(kv);
		}
		p = e + 1;
	}
}

static HTTPMethod parseMethod(const std::string& m)
{
	if (m == "GET") return HTTP_GET;
	if (m == "POST") return HTTP_POST;
	if (m == "PUT") return HTTP_PUT;
	if (m == "PATCH") return HTTP_PATCH;
	if (m == "DELETE") return HTTP_DELETE;
	if (m == "OPTIONS") return HTTP_OPTIONS;
	if (m == "HEAD") return HTTP_HEAD;
	return HTTP_ANY;
}

bool ESP8266WebServer::readRequest(long long h)
{
	std::string data;
	char buf[4096];
	unsigned long start = millis();
	size_t headerEnd;
	while ((headerEnd = data.find("\r\n\r\n")) == std::string::npos)
	{
		if (millis() - start > HTTP_MAX_DATA_WAIT || data.size() > 64 * 1024)
		{
			return false;
		}
		int n = net::recv(h, buf, sizeof(buf), 200);
		if (n == -2)
		{
			continue;
		}
		if (n <= 0)
		{
			return false;
		}
		data.append(buf, n);
	}

	std::string head = data.substr(0, headerEnd);
	std::string body = data.substr(headerEnd + 4);

	size_t lineEnd = head.find("\r\n");
	std::string requestLine = head.substr(0, lineEnd);
	size_t sp1 = requestLine.find(' ');
	size_t sp2 = requestLine.find(' ', sp1 + 1);
	if (sp1 == std::string::npos || sp2 == std::string::npos)
	{
		return false;
	}
	_currentMethod = parseMethod(requestLine.substr(0, sp1));
	std::string target = requestLine.substr(sp1 + 1, sp2 - sp1 - 1);
	size_t q = target.find('?');
	_currentUri = urlDecode(String(target.substr(0, q)));
	_args.clear();
	_headers.clear();
	_hostHeader = "";
	if (q != std::string::npos)
	{
		parseArgs(String(target.substr(q + 1)));
	}

	size_t contentLength = 0;
	String contentType;
	size_t p = (lineEnd == std::string::npos) ? head.size() : lineEnd + 2;
	while (p < head.size())
	{
		size_t e = head.find("\r\n", p);
		if (e == std::string::npos)
		{
			e = head.size();
		}
		std::string line = head.substr(p, e - p);
		size_t colon = line.find(':');
		if (colon != std::string::npos)
		{
			String name(line.substr(0, colon));
			String value(line.substr(colon + 1));
			value.trim();
			if (name.equalsIgnoreCase("Content-Length"))
			{
				contentLength = (size_t) value.toInt();
			}
			else if (name.equalsIgnoreCase("Content-Type"))
			{
				contentType = value;
			}
			else if (name.equalsIgnoreCase("Host"))
			{
				_hostHeader = value;
			}
			for (const auto& k : _headerKeys)
			{
				if (name.equalsIgnoreCase(k))
				{
					_headers.push_back(KV{k, value});
				}
			}
		}
		p = e + 2;
	}

	while (body.size() < contentLength)
	{
		if (millis() - start > HTTP_MAX_DATA_WAIT)
		{
			return false;
		}
		int n = net::recv(h, buf, sizeof(buf), 200);
		if (n == -2)
		{
			continue;
		}
		if (n <= 0)
		{
			return false;
		}
		body.append(buf, n);
	}

	if (contentLength > 0 || !body.empty())
	{
		// wie im ESP-Core: Formulare werden zu Argumenten, sonst gibt es "plain"
		if (contentType.startsWith("application/x-www-form-urlencoded"))
		{
			parseArgs(String(body));
		}
		else
		{
			_args.push_back(KV{String("plain"), String(body)});
		}
	}
	return true;
}

void ESP8266WebServer::handleClient()
{
	if (_listener < 0 || !sim::wifiOn())
	{
		return;
	}
	long long h = net::accept(_listener, 0);
	if (h == net::INVALID)
	{
		return;
	}
	_current = h;
	_responded = false;
	_chunked = false;
	_contentLength = CONTENT_LENGTH_NOT_SET;
	_responseHeaders = "";

	if (readRequest(h))
	{
		THandlerFunction handler;
		for (const auto& r : _routes)
		{
			if (r.uri == _currentUri && (r.method == HTTP_ANY || r.method == _currentMethod))
			{
				handler = r.fn;
				break;
			}
		}
		if (handler)
		{
			handler();
		}
		else if (_notFoundHandler)
		{
			_notFoundHandler();
		}
		else
		{
			send(404, "text/plain", String("Not found: ") + _currentUri);
		}
		if (!_responded)
		{
			send(500, "text/plain", "Handler hat keine Antwort gesendet (NodeMCU-Simulator)");
		}
	}
	net::close(h);
	_current = -1;
}

void ESP8266WebServer::sendRaw(const char* data, size_t len)
{
	if (_current >= 0 && len > 0)
	{
		net::sendAll(_current, data, len);
	}
}

void ESP8266WebServer::sendHeader(const String& name, const String& value, bool first)
{
	String line = name + ": " + value + "\r\n";
	if (first)
	{
		_responseHeaders = line + _responseHeaders;
	}
	else
	{
		_responseHeaders += line;
	}
}

String ESP8266WebServer::makeHeader(int code, const char* contentType, size_t contentLength)
{
	String h = String("HTTP/1.1 ") + code + " " + responseCodeToString(code) + "\r\n";
	if (contentType && *contentType)
	{
		h += String("Content-Type: ") + contentType + "\r\n";
	}
	if (_contentLength == CONTENT_LENGTH_UNKNOWN)
	{
		_chunked = false;   // ohne Laenge: Verbindung wird nach dem Inhalt geschlossen
	}
	else
	{
		size_t len = (_contentLength != CONTENT_LENGTH_NOT_SET) ? _contentLength : contentLength;
		h += String("Content-Length: ") + (unsigned long) len + "\r\n";
	}
	if (_corsEnabled)
	{
		h += "Access-Control-Allow-Origin: *\r\n";
	}
	h += _responseHeaders;
	h += "Connection: close\r\n\r\n";
	_responseHeaders = "";
	return h;
}

void ESP8266WebServer::send(int code, const char* content_type, const String& content)
{
	send(code, content_type, content.c_str(), content.length());
}

void ESP8266WebServer::send(int code, const char* content_type, const char* content, size_t contentLength)
{
	if (_responded)
	{
		return;
	}
	String head = makeHeader(code, content_type ? content_type : "text/html", contentLength);
	sendRaw(head.c_str(), head.length());
	if (_currentMethod != HTTP_HEAD)
	{
		sendRaw(content, contentLength);
	}
	_responded = true;
}

void ESP8266WebServer::send_P(int code, PGM_P content_type, PGM_P content)
{
	send(code, content_type, content, content ? strlen(content) : 0);
}

void ESP8266WebServer::send_P(int code, PGM_P content_type, PGM_P content, size_t contentLength)
{
	send(code, content_type, content, contentLength);
}

void ESP8266WebServer::sendContent(const String& content)
{
	sendContent(content.c_str(), content.length());
}

void ESP8266WebServer::sendContent(const char* content, size_t size)
{
	sendRaw(content, size);
}

void ESP8266WebServer::sendContent_P(PGM_P content)
{
	sendContent(content, strlen(content));
}

void ESP8266WebServer::sendContent_P(PGM_P content, size_t size)
{
	sendContent(content, size);
}

String ESP8266WebServer::arg(const String& name) const
{
	for (const auto& kv : _args)
	{
		if (kv.key == name)
		{
			return kv.value;
		}
	}
	return String();
}

const String& ESP8266WebServer::arg(int i) const
{
	return (i >= 0 && i < (int) _args.size()) ? _args[i].value : EMPTY;
}

const String& ESP8266WebServer::argName(int i) const
{
	return (i >= 0 && i < (int) _args.size()) ? _args[i].key : EMPTY;
}

bool ESP8266WebServer::hasArg(const String& name) const
{
	for (const auto& kv : _args)
	{
		if (kv.key == name)
		{
			return true;
		}
	}
	return false;
}

void ESP8266WebServer::collectHeaders(const char* headerKeys[], const size_t headerKeysCount)
{
	_headerKeys.clear();
	for (size_t i = 0; i < headerKeysCount; i++)
	{
		_headerKeys.push_back(String(headerKeys[i]));
	}
}

String ESP8266WebServer::header(const String& name) const
{
	for (const auto& kv : _headers)
	{
		if (kv.key.equalsIgnoreCase(name))
		{
			return kv.value;
		}
	}
	return String();
}

const String& ESP8266WebServer::header(int i) const
{
	return (i >= 0 && i < (int) _headers.size()) ? _headers[i].value : EMPTY;
}

const String& ESP8266WebServer::headerName(int i) const
{
	return (i >= 0 && i < (int) _headers.size()) ? _headers[i].key : EMPTY;
}

bool ESP8266WebServer::hasHeader(const String& name) const
{
	for (const auto& kv : _headers)
	{
		if (kv.key.equalsIgnoreCase(name))
		{
			return true;
		}
	}
	return false;
}

bool ESP8266WebServer::authenticate(const char* username, const char* password)
{
	(void) username;
	(void) password;
	return true;   // im Simulator keine Anmeldung
}

void ESP8266WebServer::requestAuthentication(HTTPAuthMethod mode, const char* realm, const String& authFailMsg)
{
	(void) mode;
	(void) realm;
	send(401, "text/plain", authFailMsg);
}
