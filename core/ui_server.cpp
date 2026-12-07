// HTTP-Server der NodeMCU-Oberflaeche (eigener Thread, Port NODEMCU_SIM_UI_PORT)
#include "Arduino.h"
#include "sim.h"
#include "net.h"
#include <map>
#include <thread>
#include <vector>

extern const char* const NODEMCU_SIM_UI_HTML;   // generiert aus ui/index.html

namespace
{
	struct Request
	{
		std::string method;
		std::string path;
		std::string query;
		std::string body;
	};

	bool readRequest(net::Handle h, Request& req)
	{
		std::string data;
		char buf[4096];
		size_t headerEnd = std::string::npos;
		unsigned long start = millis();
		while (headerEnd == std::string::npos)
		{
			if (millis() - start > 3000 || data.size() > 64 * 1024)
			{
				return false;
			}
			int n = net::recv(h, buf, sizeof(buf), 500);
			if (n == -2)
			{
				continue;
			}
			if (n <= 0)
			{
				return false;
			}
			data.append(buf, n);
			headerEnd = data.find("\r\n\r\n");
		}
		std::string head = data.substr(0, headerEnd);
		req.body = data.substr(headerEnd + 4);

		size_t sp1 = head.find(' ');
		size_t sp2 = head.find(' ', sp1 + 1);
		if (sp1 == std::string::npos || sp2 == std::string::npos)
		{
			return false;
		}
		req.method = head.substr(0, sp1);
		std::string target = head.substr(sp1 + 1, sp2 - sp1 - 1);
		size_t q = target.find('?');
		req.path = target.substr(0, q);
		req.query = (q == std::string::npos) ? "" : target.substr(q + 1);

		size_t contentLength = 0;
		std::string lower = head;
		for (auto& c : lower)
		{
			c = (char) tolower((unsigned char) c);
		}
		size_t cl = lower.find("\r\ncontent-length:");
		if (cl != std::string::npos)
		{
			contentLength = (size_t) atol(head.c_str() + cl + 17);
		}
		while (req.body.size() < contentLength)
		{
			if (millis() - start > 5000)
			{
				return false;
			}
			int n = net::recv(h, buf, sizeof(buf), 500);
			if (n == -2)
			{
				continue;
			}
			if (n <= 0)
			{
				return false;
			}
			req.body.append(buf, n);
		}
		return true;
	}

	void respond(net::Handle h, int code, const char* type, const std::string& body)
	{
		const char* text = code == 200 ? "OK" : (code == 404 ? "Not Found" : (code == 400 ? "Bad Request" : "Error"));
		char head[256];
		int n = snprintf(head, sizeof(head),
			"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
			code, text, type, (unsigned) body.size());
		std::string all(head, n);
		all += body;
		net::sendAll(h, all.data(), all.size());
	}

	std::string jsonEscape(const std::string& s)
	{
		std::string out;
		out.reserve(s.size() + 8);
		for (unsigned char c : s)
		{
			switch (c)
			{
				case '"': out += "\\\""; break;
				case '\\': out += "\\\\"; break;
				case '\n': out += "\\n"; break;
				case '\r': out += "\\r"; break;
				case '\t': out += "\\t"; break;
				default:
					if (c < 0x20)
					{
						char b[8];
						snprintf(b, sizeof(b), "\\u%04x", c);
						out += b;
					}
					else
					{
						out += (char) c;
					}
			}
		}
		return out;
	}

	// sehr kleiner JSON-Leser fuer flache Objekte wie {"pin": 13, "value": 0}
	bool jsonRaw(const std::string& body, const char* key, std::string& out)
	{
		std::string k = std::string("\"") + key + "\"";
		size_t p = body.find(k);
		if (p == std::string::npos)
		{
			return false;
		}
		p = body.find(':', p + k.size());
		if (p == std::string::npos)
		{
			return false;
		}
		p++;
		while (p < body.size() && isspace((unsigned char) body[p]))
		{
			p++;
		}
		if (p < body.size() && body[p] == '"')
		{
			size_t e = body.find('"', p + 1);
			if (e == std::string::npos)
			{
				return false;
			}
			out = body.substr(p + 1, e - p - 1);
			return true;
		}
		size_t e = p;
		while (e < body.size() && body[e] != ',' && body[e] != '}' && !isspace((unsigned char) body[e]))
		{
			e++;
		}
		out = body.substr(p, e - p);
		return !out.empty();
	}

	std::string queryValue(const std::string& query, const char* key)
	{
		std::string k = std::string(key) + "=";
		size_t p = 0;
		while (p < query.size())
		{
			size_t e = query.find('&', p);
			if (e == std::string::npos)
			{
				e = query.size();
			}
			if (query.compare(p, k.size(), k) == 0)
			{
				return query.substr(p + k.size(), e - p - k.size());
			}
			p = e + 1;
		}
		return "";
	}

	// "D7", "13", "GPIO13", "A0" -> GPIO-Nummer (A0 = 17)
	int parsePin(const std::string& s)
	{
		static const int dmap[] = {16, 5, 4, 0, 2, 14, 12, 13, 15, 3, 1};
		if (s.empty())
		{
			return -1;
		}
		if (s == "A0" || s == "a0")
		{
			return sim::PIN_A0;
		}
		if (s == "RX") return 3;
		if (s == "TX") return 1;
		if ((s[0] == 'D' || s[0] == 'd') && s.size() >= 2 && isdigit((unsigned char) s[1]))
		{
			int d = atoi(s.c_str() + 1);
			return (d >= 0 && d <= 10) ? dmap[d] : -1;
		}
		if (s.compare(0, 4, "GPIO") == 0)
		{
			return atoi(s.c_str() + 4);
		}
		if (isdigit((unsigned char) s[0]))
		{
			return atoi(s.c_str());
		}
		return -1;
	}

	const char* modeName(const sim::Pin& p)
	{
		if (!p.modeSet)
		{
			return p.used ? "INPUT" : "UNSET";
		}
		switch (p.mode)
		{
			case INPUT: return "INPUT";
			case OUTPUT: return "OUTPUT";
			case INPUT_PULLUP: return "INPUT_PULLUP";
			case OUTPUT_OPEN_DRAIN: return "OUTPUT_OPEN_DRAIN";
			case INPUT_PULLDOWN_16: return "INPUT_PULLDOWN_16";
			default: return "INPUT";
		}
	}

	// ------------------------------------------------------------ Beschriftungen aus Kommentaren
	// Datei von simulate.py, eine Zeile pro pinMode-Aufruf mit Kommentar:
	//   <dateiname>\t<zeile>\t<text>

	std::string baseName(const char* path)
	{
		const char* b = path;
		for (const char* q = path; *q; q++)
		{
			if (*q == '/' || *q == '\\')
			{
				b = q + 1;
			}
		}
		std::string s(b);
		for (char& ch : s)
		{
			ch = (char) tolower((unsigned char) ch);
		}
		return s;
	}

	const std::map<std::string, std::string>& commentLabels()
	{
		static std::map<std::string, std::string> labels = []()
		{
			std::map<std::string, std::string> m;
			const std::string& path = sim::config().labelsFile;
			FILE* f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
			if (!f)
			{
				return m;
			}
			char line[1024];
			while (fgets(line, sizeof(line), f))
			{
				std::string s(line);
				while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
				{
					s.pop_back();
				}
				size_t t1 = s.find('\t');
				size_t t2 = t1 == std::string::npos ? t1 : s.find('\t', t1 + 1);
				if (t2 == std::string::npos)
				{
					continue;
				}
				m[baseName(s.substr(0, t1).c_str()) + ":" + s.substr(t1 + 1, t2 - t1 - 1)] = s.substr(t2 + 1);
			}
			fclose(f);
			return m;
		}();
		return labels;
	}

	std::string pinLabel(const sim::Pin& p)
	{
		if (!p.srcFile)
		{
			return "";
		}
		const auto& m = commentLabels();
		auto it = m.find(baseName(p.srcFile) + ":" + std::to_string(p.srcLine));
		return it == m.end() ? std::string() : it->second;
	}

	std::string stateJson()
	{
		std::lock_guard<std::recursive_mutex> lock(sim::mutex());
		const sim::Config& c = sim::config();
		std::string s;
		char buf[512];
		snprintf(buf, sizeof(buf),
			"{\"boot\":%u,\"restarts\":%d,\"uptime\":%lu,\"name\":\"%s\",\"webPort\":%d,\"wifi\":%s,\"offline\":%s,"
			"\"analog\":%d,\"a0Used\":%s,\"pwmRange\":%u,\"pins\":[",
			sim::bootId(), c.restarts, millis(), jsonEscape(c.name).c_str(), c.webPort,
			sim::wifiOn() ? "true" : "false", c.offline ? "true" : "false",
			sim::analogValue(), sim::a0Used() ? "true" : "false", sim::pwmRange());
		s += buf;
		for (int i = 0; i < sim::NUM_GPIO; i++)
		{
			const sim::Pin& p = sim::pins()[i];
			snprintf(buf, sizeof(buf),
				"%s{\"gpio\":%d,\"used\":%s,\"mode\":\"%s\",\"value\":%d,\"ext\":%d,\"pwm\":%d,\"tone\":%u,\"changed\":%u,\"changes\":%u,\"isr\":%s}",
				i ? "," : "", i, p.used ? "true" : "false", modeName(p), sim::levelLocked(i),
				p.ext == sim::EXT_HIGH ? 1 : (p.ext == sim::EXT_LOW ? 0 : -1),
				p.pwmOn ? p.pwm : -1, p.toneFreq, p.changed, p.changes, p.isrMode ? "true" : "false");
			s += buf;
			std::string lbl = pinLabel(p);
			if (!lbl.empty())
			{
				s.insert(s.size() - 1, ",\"label\":\"" + jsonEscape(lbl) + "\"");
			}
		}
		s += "],\"sensors\":[";
		bool first = true;
		for (int i = 0; i < sim::MAX_SENSORS; i++)
		{
			const sim::Sensor& x = sim::sensors()[i];
			if (!x.used)
			{
				continue;
			}
			snprintf(buf, sizeof(buf), "%s{\"name\":\"%s\",\"type\":\"%s\",\"pin\":%d,\"value\":%.2f,\"connected\":%s}",
				first ? "" : ",", jsonEscape(x.name).c_str(), jsonEscape(x.type).c_str(), x.pin, x.value, x.connected ? "true" : "false");
			s += buf;
			first = false;
		}
		std::string dummy;
		size_t pos = sim::serialRead((size_t) -1, dummy);
		snprintf(buf, sizeof(buf), "],\"serialPos\":%u}", (unsigned) pos);
		s += buf;
		return s;
	}

	std::string readFile(const std::string& path, bool* ok)
	{
		*ok = false;
		if (path.empty())
		{
			return "";
		}
		FILE* f = fopen(path.c_str(), "rb");
		if (!f)
		{
			return "";
		}
		std::string data;
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
		{
			data.append(buf, n);
		}
		fclose(f);
		*ok = true;
		return data;
	}

	// liefert true, wenn nach der Antwort neu gestartet werden soll
	bool handle(net::Handle h, const Request& req)
	{
		const char* JSON = "application/json; charset=utf-8";
		std::string v;

		if (req.method == "GET" && (req.path == "/" || req.path == "/index.html"))
		{
			bool ok;
			std::string page = readFile(sim::config().uiFile, &ok);
			respond(h, 200, "text/html; charset=utf-8", ok ? page : std::string(NODEMCU_SIM_UI_HTML));
		}
		else if (req.method == "GET" && req.path == "/api/state")
		{
			respond(h, 200, JSON, stateJson());
		}
		else if (req.method == "GET" && req.path == "/api/config")
		{
			bool ok;
			std::string cfg = readFile(sim::config().configFile, &ok);
			respond(h, 200, JSON, ok && !cfg.empty() ? cfg : std::string("{}"));
		}
		else if (req.method == "GET" && req.path == "/api/serial")
		{
			std::string since = queryValue(req.query, "since");
			std::string text;
			size_t pos = sim::serialRead(since.empty() ? 0 : (size_t) strtoull(since.c_str(), NULL, 10), text);
			char head[64];
			snprintf(head, sizeof(head), "{\"pos\":%u,\"text\":\"", (unsigned) pos);
			respond(h, 200, JSON, std::string(head) + jsonEscape(text) + "\"}");
		}
		else if (req.method == "POST" && req.path == "/api/pin")
		{
			if (!jsonRaw(req.body, "pin", v))
			{
				respond(h, 400, JSON, "{\"error\":\"pin fehlt\"}");
				return false;
			}
			int gpio = parsePin(v);
			if (gpio < 0 || gpio >= sim::NUM_GPIO)
			{
				respond(h, 400, JSON, "{\"error\":\"unbekannter Pin\"}");
				return false;
			}
			uint8_t ext = sim::EXT_NONE;
			if (jsonRaw(req.body, "value", v))
			{
				if (v == "1" || v == "true") ext = sim::EXT_HIGH;
				else if (v == "0" || v == "false") ext = sim::EXT_LOW;
			}
			sim::setExternal(gpio, ext);
			sim::saveState();
			respond(h, 200, JSON, "{\"ok\":true}");
		}
		else if (req.method == "POST" && req.path == "/api/analog")
		{
			if (!jsonRaw(req.body, "value", v))
			{
				respond(h, 400, JSON, "{\"error\":\"value fehlt\"}");
				return false;
			}
			{
				std::lock_guard<std::recursive_mutex> lock(sim::mutex());
				sim::analogValue() = constrain(atoi(v.c_str()), 0, 1023);
			}
			sim::saveState();
			respond(h, 200, JSON, "{\"ok\":true}");
		}
		else if (req.method == "POST" && req.path == "/api/sensor")
		{
			if (!jsonRaw(req.body, "name", v))
			{
				respond(h, 400, JSON, "{\"error\":\"name fehlt\"}");
				return false;
			}
			std::lock_guard<std::recursive_mutex> lock(sim::mutex());
			bool found = false;
			for (int i = 0; i < sim::MAX_SENSORS; i++)
			{
				sim::Sensor& x = sim::sensors()[i];
				if (x.used && v == x.name)
				{
					std::string val;
					if (jsonRaw(req.body, "value", val))
					{
						x.value = atof(val.c_str());
					}
					if (jsonRaw(req.body, "connected", val))
					{
						x.connected = (val == "true" || val == "1");
					}
					found = true;
				}
			}
			if (!found)
			{
				respond(h, 404, JSON, "{\"error\":\"Sensor unbekannt\"}");
				return false;
			}
			sim::saveState();
			respond(h, 200, JSON, "{\"ok\":true}");
		}
		else if (req.method == "POST" && req.path == "/api/control")
		{
			jsonRaw(req.body, "action", v);
			if (v == "wifi_off" || v == "wifi_on")
			{
				sim::setWifiOn(v == "wifi_on");
				sim::log("WLAN %s", v == "wifi_on" ? "verbunden" : "getrennt (simuliert)");
				sim::saveState();
				respond(h, 200, JSON, "{\"ok\":true}");
			}
			else if (v == "restart")
			{
				respond(h, 200, JSON, "{\"ok\":true}");
				return true;
			}
			else if (v == "eeprom_reset")
			{
				remove(sim::config().eepromFile.c_str());
				sim::log("EEPROM geloescht");
				respond(h, 200, JSON, "{\"ok\":true}");
				return true;
			}
			else
			{
				respond(h, 400, JSON, "{\"error\":\"unbekannte Aktion\"}");
			}
		}
		else
		{
			respond(h, 404, "text/plain; charset=utf-8", "Not found");
		}
		return false;
	}

	void serverThread(net::Handle listener)
	{
		for (;;)
		{
			net::Handle h = net::accept(listener, 1000);
			if (h == net::INVALID)
			{
				continue;
			}
			Request req;
			bool doRestart = false;
			if (readRequest(h, req))
			{
				doRestart = handle(h, req);
			}
			net::close(h);
			if (doRestart)
			{
				sim::restart("Oberflaeche");
			}
		}
	}
}

namespace sim
{
	void uiServerStart()
	{
		int err = 0;
		net::Handle l = net::listenTcp((uint16_t) config().uiPort, true, &err);
		if (l == net::INVALID)
		{
			log("FEHLER: Port %d fuer die NodeMCU-Oberflaeche ist belegt (Fehler %d). Anderen Port mit --ui-port waehlen.", config().uiPort, err);
			quit(2);
		}
		std::thread(serverThread, l).detach();
	}
}
