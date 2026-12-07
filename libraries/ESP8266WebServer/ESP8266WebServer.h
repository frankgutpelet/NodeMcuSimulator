// NodeMCU-Simulator: echter HTTP-Server auf localhost (Port 80 des Sketches -> --web-port)
#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>
#include <ESP8266WiFi.h>

enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS };
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
enum HTTPAuthMethod { BASIC_AUTH, DIGEST_AUTH };

#define CONTENT_LENGTH_UNKNOWN ((size_t) -1)
#define CONTENT_LENGTH_NOT_SET ((size_t) -2)
#define HTTP_DOWNLOAD_UNIT_SIZE 1460
#define HTTP_MAX_DATA_WAIT 5000
#define HTTP_MAX_SEND_WAIT 5000
#define HTTP_MAX_CLOSE_WAIT 2000

class ESP8266WebServer
{
	public:
		typedef std::function<void(void)> THandlerFunction;

		ESP8266WebServer(int port = 80);
		ESP8266WebServer(IPAddress addr, int port = 80);
		~ESP8266WebServer();

		void begin();
		void begin(uint16_t port);
		void handleClient();
		void close();
		void stop() { close(); }

		void on(const String& uri, THandlerFunction handler);
		void on(const String& uri, HTTPMethod method, THandlerFunction fn);
		void on(const String& uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn);
		void onNotFound(THandlerFunction fn) { _notFoundHandler = fn; }
		void onFileUpload(THandlerFunction fn) { (void) fn; }

		const String& uri() const { return _currentUri; }
		HTTPMethod method() const { return _currentMethod; }
		WiFiClient& client() { return _client; }

		String arg(const String& name) const;
		const String& arg(int i) const;
		const String& argName(int i) const;
		int args() const { return (int) _args.size(); }
		bool hasArg(const String& name) const;

		void collectHeaders(const char* headerKeys[], const size_t headerKeysCount);
		String header(const String& name) const;
		const String& header(int i) const;
		const String& headerName(int i) const;
		int headers() const { return (int) _headers.size(); }
		bool hasHeader(const String& name) const;
		const String& hostHeader() const { return _hostHeader; }

		bool authenticate(const char* username, const char* password);
		void requestAuthentication(HTTPAuthMethod mode = BASIC_AUTH, const char* realm = NULL, const String& authFailMsg = String(""));

		void send(int code, const char* content_type = NULL, const String& content = String(""));
		void send(int code, char* content_type, const String& content) { send(code, (const char*) content_type, content); }
		void send(int code, const String& content_type, const String& content) { send(code, content_type.c_str(), content); }
		void send(int code, const char* content_type, const char* content, size_t contentLength);
		void send_P(int code, PGM_P content_type, PGM_P content);
		void send_P(int code, PGM_P content_type, PGM_P content, size_t contentLength);
		void sendHeader(const String& name, const String& value, bool first = false);
		void setContentLength(const size_t contentLength) { _contentLength = contentLength; }
		void sendContent(const String& content);
		void sendContent(const char* content, size_t size);
		void sendContent_P(PGM_P content);
		void sendContent_P(PGM_P content, size_t size);
		void enableCORS(bool value = true) { _corsEnabled = value; }
		void enableCrossOrigin(bool value = true) { enableCORS(value); }

		static String urlDecode(const String& text);
		static String responseCodeToString(int code);

	private:
		struct Route
		{
			String uri;
			HTTPMethod method;
			THandlerFunction fn;
		};
		struct KV
		{
			String key;
			String value;
		};

		bool readRequest(long long h);
		void parseArgs(const String& data);
		void sendRaw(const char* data, size_t len);
		String makeHeader(int code, const char* contentType, size_t contentLength);

		uint16_t _port;
		long long _listener = -1;
		long long _current = -1;
		WiFiClient _client;
		std::vector<Route> _routes;
		THandlerFunction _notFoundHandler;
		String _currentUri;
		HTTPMethod _currentMethod = HTTP_GET;
		std::vector<KV> _args;
		std::vector<KV> _headers;
		std::vector<String> _headerKeys;
		String _hostHeader;
		String _responseHeaders;
		size_t _contentLength = CONTENT_LENGTH_NOT_SET;
		bool _responded = false;
		bool _chunked = false;
		bool _corsEnabled = false;
};
