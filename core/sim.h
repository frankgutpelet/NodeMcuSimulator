// NodeMCU-Simulator: interne Schnittstelle zwischen Sketch-Nachbauten und Oberflaeche
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string>
#include <mutex>

namespace sim
{
	// ------------------------------------------------------------ Konfiguration
	// Kommt aus Umgebungsvariablen (gesetzt von simulate.py), damit sie auch
	// schon in globalen Konstruktoren des Sketches verfuegbar ist.
	struct Config
	{
		std::string name;        // NODEMCU_SIM_NAME
		int webPort;             // NODEMCU_SIM_WEB_PORT (Port 80 des Sketches)
		int uiPort;              // NODEMCU_SIM_UI_PORT
		bool offline;            // NODEMCU_SIM_OFFLINE
		std::string eepromFile;  // NODEMCU_SIM_EEPROM
		bool resetEeprom;        // NODEMCU_SIM_RESET_EEPROM: Datei vor dem ersten Zugriff loeschen
		std::string stateFile;   // NODEMCU_SIM_STATE  (Eingaenge ueber Neustarts hinweg)
		std::string initFile;    // NODEMCU_SIM_INIT   (Startwerte aus nodemcu-sim.json)
		std::string configFile;  // NODEMCU_SIM_CONFIG (nodemcu-sim.json fuer die Oberflaeche)
		std::string uiFile;      // NODEMCU_SIM_UI_FILE (optional: index.html von Platte statt eingebettet)
		std::string labelsFile;  // NODEMCU_SIM_LABELS (Kommentare an den pinMode-Aufrufen)
		int restarts;            // NODEMCU_SIM_RESTARTS
		bool launcher;           // NODEMCU_SIM_LAUNCHER: simulate.py startet nach Exit-Code 3 neu
	};
	const Config& config();

	const int EXIT_RESTART = 3;

	void log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));  // Simulator-Meldung auf der Konsole
	[[noreturn]] void restart(const char* reason);
	[[noreturn]] void quit(int code);
	int restartCount();
	uint32_t bootId();

	// ------------------------------------------------------------ Serial
	void serialWrite(const char* data, size_t len);
	size_t serialRead(size_t since, std::string& out);   // liefert neue Endposition

	// ------------------------------------------------------------ Pins
	const int NUM_GPIO = 17;   // GPIO 0..16
	const int PIN_A0 = 17;

	enum ExtLevel : uint8_t { EXT_NONE = 0, EXT_LOW = 1, EXT_HIGH = 2 };

	// nur POD: wird vor allen Konstruktoren mit 0 initialisiert
	struct Pin
	{
		bool used;          // vom Sketch angesprochen
		bool modeSet;       // pinMode() wurde aufgerufen
		uint8_t mode;       // INPUT, OUTPUT, INPUT_PULLUP, ...
		uint8_t out;        // per digitalWrite gesetzter Pegel
		uint8_t ext;        // von aussen (Oberflaeche) angelegter Pegel, ExtLevel
		bool pwmOn;
		int pwm;            // analogWrite-Wert
		uint32_t toneFreq;
		uint32_t toneUntil;
		uint32_t changed;   // millis() der letzten Pegelaenderung
		uint32_t changes;   // Anzahl Pegelaenderungen (fuer kurze Pulse in der Oberflaeche)
		int isrMode;        // 0 = kein Interrupt
		uint32_t isrPending;
		const char* srcFile;   // Aufrufstelle des letzten pinMode() (fuer die Beschriftung)
		int srcLine;
	};

	std::recursive_mutex& mutex();
	Pin* pins();                       // Feld mit NUM_GPIO Eintraegen
	int levelLocked(int gpio);         // Pegel, den digitalRead() liefern wuerde (mutex halten!)
	void setExternal(int gpio, uint8_t ext);   // von der Oberflaeche
	int& analogValue();
	uint32_t& pwmRange();
	bool& a0Used();

	bool wifiOn();
	void setWifiOn(bool on);

	// ------------------------------------------------------------ Sensoren
	struct Sensor
	{
		bool used;
		char name[24];
		char type[16];
		int pin;
		double value;
		bool connected;
	};
	const int MAX_SENSORS = 8;
	Sensor* sensors();
	// Sensor suchen oder mit Standardwert anlegen; liefert Index
	int sensorRegister(const char* name, const char* type, int pin, double initial);
	bool sensorRead(const char* name, double* value);   // false = getrennt / unbekannt

	// ------------------------------------------------------------ Ablauf
	void service();      // Software-Timer, Interrupts, tone(); laeuft im Sketch-Thread
	void loadState();    // Startwerte und gespeicherte Eingaenge laden
	void saveState();    // Eingaenge fuer den naechsten Neustart sichern

	void uiServerStart();
}
