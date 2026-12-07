// Einstieg der sketch.exe: Oberflaeche starten, setup() und endlos loop()
#include "Arduino.h"
#include "sim.h"
#include "net.h"

int main(int argc, char** argv)
{
	(void) argc;
	(void) argv;
	platform::init();
	sim::loadState();

	const sim::Config& c = sim::config();
	sim::uiServerStart();
	if (c.restarts == 0)
	{
		sim::log("%s: Webinterface http://localhost:%d  |  NodeMCU-Oberflaeche http://localhost:%d", c.name.c_str(), c.webPort, c.uiPort);
		if (c.offline)
		{
			sim::log("offline: Verbindungen nach aussen sind gesperrt, nur localhost");
		}
	}
	else
	{
		sim::log("Neustart #%d", c.restarts);
	}

	setup();
	for (;;)
	{
		loop();
		sim::service();
		// der ESP laeuft ohne Pause durch; 1 ms haelt die CPU-Last klein
		platform::sleepMs(1);
	}
	return 0;
}
