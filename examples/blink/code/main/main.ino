// Minimalprojekt zum Testen des Simulators:
// - Onboard-LED (D4) blinkt
// - Taster an D3 schaltet das Relais an D1 um
// - Schalter an D7 wird auf Serial gemeldet
// - A0 wird jede Sekunde ausgegeben
// - kleine Webseite auf Port 80 (im Simulator http://localhost:8080)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP_EEPROM.h>

ESP8266WebServer server(80);

const int ledPin = LED_BUILTIN;   // D4, LOW = an
const int relayPin = D1;
const int buttonPin = D3;
const int switchPin = D7;

bool relayOn = false;
int lastButton = HIGH;
int lastSwitch = -1;
unsigned long lastBlink = 0;
unsigned long lastReport = 0;
uint32_t bootCount = 0;

void setup()
{
  Serial.begin(115200);
  Serial.println();
  Serial.println("blink: Start");

  pinMode(ledPin, OUTPUT);
  pinMode(relayPin, OUTPUT);
  // Taster: Relais umschalten
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(switchPin, INPUT_PULLUP);   // Schalter (wird gemeldet)
  digitalWrite(relayPin, LOW);

  EEPROM.begin(sizeof(bootCount));
  EEPROM.get(0, bootCount);
  bootCount++;
  EEPROM.put(0, bootCount);
  EEPROM.commit();
  Serial.printf("Start Nr. %u\n", bootCount);

  WiFi.mode(WIFI_STA);
  WiFi.begin("ssid", "passwort");

  server.on("/", handleRoot);
  server.on("/relay", HTTP_POST, handleRelay);
  server.begin();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void loop()
{
  server.handleClient();

  if (millis() - lastBlink >= 500)
  {
    lastBlink = millis();
    digitalWrite(ledPin, !digitalRead(ledPin));
  }

  int b = digitalRead(buttonPin);
  if (b != lastButton)
  {
    lastButton = b;
    if (b == LOW)
    {
      setRelay(!relayOn);
    }
  }

  int s = digitalRead(switchPin);
  if (s != lastSwitch)
  {
    lastSwitch = s;
    Serial.println(String("Schalter D7: ") + (s == LOW ? "geschlossen" : "offen"));
  }

  if (millis() - lastReport >= 5000)
  {
    lastReport = millis();
    Serial.printf("A0 = %d, freier Heap %u\n", analogRead(A0), ESP.getFreeHeap());
  }
}

void setRelay(bool on)
{
  relayOn = on;
  digitalWrite(relayPin, on ? HIGH : LOW);
  Serial.println(on ? "Relais EIN" : "Relais AUS");
}

void handleRoot()
{
  String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'><title>blink</title></head><body>"
                  "<h1>blink</h1><p>Relais: ");
  html += relayOn ? "EIN" : "AUS";
  html += F("</p><form method='post' action='/relay'><button>Umschalten</button></form>");
  html += "<p>Start Nr. " + String(bootCount) + ", A0 = " + String(analogRead(A0)) + "</p></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

void handleRelay()
{
  setRelay(!relayOn);
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}
