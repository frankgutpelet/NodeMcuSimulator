// Konfiguration, Serial-Puffer, Sensoren, Neustart und gespeicherte Eingaenge
#include "Arduino.h"
#include "sim.h"
#include "net.h"
#include <atomic>
#include <chrono>
#include <vector>

namespace sim
{
	static std::string envStr(const char* name, const char* def)
	{
		const char* v = getenv(name);
		return (v && *v) ? std::string(v) : std::string(def);
	}

	static int envInt(const char* name, int def)
	{
		const char* v = getenv(name);
		return (v && *v) ? atoi(v) : def;
	}

	const Config& config()
	{
		static Config c = []()
		{
			Config k;
			k.name = envStr("NODEMCU_SIM_NAME", "sketch");
			k.webPort = envInt("NODEMCU_SIM_WEB_PORT", 8080);
			k.uiPort = envInt("NODEMCU_SIM_UI_PORT", 8090);
			k.offline = envInt("NODEMCU_SIM_OFFLINE", 0) != 0;
			k.eepromFile = envStr("NODEMCU_SIM_EEPROM", "eeprom.bin");
			k.resetEeprom = envInt("NODEMCU_SIM_RESET_EEPROM", 0) != 0;
			k.stateFile = envStr("NODEMCU_SIM_STATE", "");
			k.initFile = envStr("NODEMCU_SIM_INIT", "");
			k.configFile = envStr("NODEMCU_SIM_CONFIG", "");
			k.uiFile = envStr("NODEMCU_SIM_UI_FILE", "");
			k.labelsFile = envStr("NODEMCU_SIM_LABELS", "");
			k.restarts = envInt("NODEMCU_SIM_RESTARTS", 0);
			k.launcher = envInt("NODEMCU_SIM_LAUNCHER", 0) != 0;
			return k;
		}();
		return c;
	}

	static std::mutex& consoleMutex()
	{
		static std::mutex m;
		return m;
	}

	void log(const char* fmt, ...)
	{
		char buf[512];
		va_list args;
		va_start(args, fmt);
		vsnprintf(buf, sizeof(buf), fmt, args);
		va_end(args);
		std::lock_guard<std::mutex> lock(consoleMutex());
		// Simulator-Meldungen grau, damit sie sich vom Serial-Output abheben
		fprintf(stdout, "\x1b[90m[sim] %s\x1b[0m\n", buf);
		fflush(stdout);
	}

	int restartCount()
	{
		return config().restarts;
	}

	uint32_t bootId()
	{
		static uint32_t id = (uint32_t) (std::chrono::system_clock::now().time_since_epoch().count() & 0x7fffffff);
		return id;
	}

	void quit(int code)
	{
		platform::hardExit(code);
	}

	void restart(const char* reason)
	{
		saveState();
		Serial.flush();
		if (config().launcher)
		{
			log("Neustart (%s)", reason);
		}
		else
		{
			log("Neustart (%s): sketch.exe beendet sich; automatischer Neustart nur ueber simulate.py", reason);
		}
		quit(EXIT_RESTART);
	}

	// ------------------------------------------------------------ Serial

	struct SerialBuffer
	{
		std::mutex m;
		std::string data;      // Inhalt ab Position 'base'
		size_t base = 0;
		bool lineStart = true;
	};

	static SerialBuffer& serialBuf()
	{
		static SerialBuffer b;
		return b;
	}

	static const size_t SERIAL_KEEP = 256 * 1024;

	void serialWrite(const char* data, size_t len)
	{
		{
			std::lock_guard<std::mutex> lock(consoleMutex());
			fwrite(data, 1, len, stdout);
			fflush(stdout);
		}
		SerialBuffer& b = serialBuf();
		std::lock_guard<std::mutex> lock(b.m);
		b.data.append(data, len);
		if (b.data.size() > SERIAL_KEEP + 64 * 1024)
		{
			size_t drop = b.data.size() - SERIAL_KEEP;
			b.data.erase(0, drop);
			b.base += drop;
		}
	}

	size_t serialRead(size_t since, std::string& out)
	{
		SerialBuffer& b = serialBuf();
		std::lock_guard<std::mutex> lock(b.m);
		size_t end = b.base + b.data.size();
		if (since > end)
		{
			since = b.base;   // Zaehler passt nicht (z.B. nach Neustart)
		}
		if (since < b.base)
		{
			since = b.base;
		}
		out.assign(b.data, since - b.base, std::string::npos);
		return end;
	}

	// ------------------------------------------------------------ Sensoren

	static Sensor g_sensors[MAX_SENSORS];

	Sensor* sensors()
	{
		return g_sensors;
	}

	int sensorRegister(const char* name, const char* type, int pin, double initial)
	{
		std::lock_guard<std::recursive_mutex> lock(mutex());
		for (int i = 0; i < MAX_SENSORS; i++)
		{
			if (g_sensors[i].used && strcmp(g_sensors[i].name, name) == 0)
			{
				if (pin >= 0 && g_sensors[i].pin < 0)
				{
					g_sensors[i].pin = pin;
				}
				return i;
			}
		}
		for (int i = 0; i < MAX_SENSORS; i++)
		{
			if (!g_sensors[i].used)
			{
				Sensor& s = g_sensors[i];
				s.used = true;
				strlcpy(s.name, name, sizeof(s.name));
				strlcpy(s.type, type, sizeof(s.type));
				s.pin = pin;
				s.value = initial;
				s.connected = true;
				return i;
			}
		}
		return -1;
	}

	bool sensorRead(const char* name, double* value)
	{
		std::lock_guard<std::recursive_mutex> lock(mutex());
		for (int i = 0; i < MAX_SENSORS; i++)
		{
			if (g_sensors[i].used && strcmp(g_sensors[i].name, name) == 0)
			{
				*value = g_sensors[i].value;
				return g_sensors[i].connected;
			}
		}
		return false;
	}

	// ------------------------------------------------------------ Zustand laden/speichern
	// Format, eine Angabe pro Zeile:
	//   pin <gpio> <0|1|->      angelegter Pegel eines Eingangs ("-" = keiner)
	//   analog <0..1023>
	//   sensor <name> <typ> <gpio|-1> <wert> <0|1>
	//   wifi <0|1>

	static void loadFile(const std::string& path)
	{
		if (path.empty())
		{
			return;
		}
		FILE* f = fopen(path.c_str(), "r");
		if (!f)
		{
			return;
		}
		char line[256];
		while (fgets(line, sizeof(line), f))
		{
			char key[32], a[64], b[64], c[64], d[64], e[64];
			int n = sscanf(line, "%31s %63s %63s %63s %63s %63s", key, a, b, c, d, e);
			if (n <= 0)
			{
				continue;
			}
			if (strcmp(key, "pin") == 0 && n >= 3)
			{
				int gpio = atoi(a);
				if (gpio >= 0 && gpio < NUM_GPIO)
				{
					pins()[gpio].ext = (b[0] == '1') ? EXT_HIGH : (b[0] == '0' ? EXT_LOW : EXT_NONE);
				}
			}
			else if (strcmp(key, "analog") == 0 && n >= 2)
			{
				analogValue() = constrain(atoi(a), 0, 1023);
			}
			else if (strcmp(key, "wifi") == 0 && n >= 2)
			{
				setWifiOn(atoi(a) != 0);
			}
			else if (strcmp(key, "sensor") == 0 && n >= 6)
			{
				int idx = sensorRegister(a, b, atoi(c), atof(d));
				if (idx >= 0)
				{
					g_sensors[idx].value = atof(d);
					g_sensors[idx].connected = atoi(e) != 0;
				}
			}
		}
		fclose(f);
	}

	void loadState()
	{
		std::lock_guard<std::recursive_mutex> lock(mutex());
		analogValue() = 512;
		loadFile(config().initFile);
		loadFile(config().stateFile);
	}

	void saveState()
	{
		const std::string& path = config().stateFile;
		if (path.empty())
		{
			return;
		}
		std::lock_guard<std::recursive_mutex> lock(mutex());
		std::string tmp = path + ".tmp";
		FILE* f = fopen(tmp.c_str(), "w");
		if (!f)
		{
			return;
		}
		for (int i = 0; i < NUM_GPIO; i++)
		{
			uint8_t ext = pins()[i].ext;
			fprintf(f, "pin %d %s\n", i, ext == EXT_HIGH ? "1" : (ext == EXT_LOW ? "0" : "-"));
		}
		fprintf(f, "analog %d\n", analogValue());
		fprintf(f, "wifi %d\n", wifiOn() ? 1 : 0);
		for (int i = 0; i < MAX_SENSORS; i++)
		{
			const Sensor& s = g_sensors[i];
			if (s.used)
			{
				fprintf(f, "sensor %s %s %d %.3f %d\n", s.name, s.type, s.pin, s.value, s.connected ? 1 : 0);
			}
		}
		fclose(f);
		remove(path.c_str());
		rename(tmp.c_str(), path.c_str());
	}

	// ------------------------------------------------------------ WLAN

	static std::atomic<int> g_wifiOff(0);   // 0 = an (Standard), damit es vor main() schon stimmt

	bool wifiOn()
	{
		return g_wifiOff.load() == 0;
	}

	void setWifiOn(bool on)
	{
		g_wifiOff.store(on ? 0 : 1);
	}
}
