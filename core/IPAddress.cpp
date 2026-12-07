#include "Arduino.h"
#include "IPAddress.h"

const IPAddress INADDR_NONE_SIM(0, 0, 0, 0);

bool IPAddress::fromString(const char* address)
{
	uint16_t acc = 0;
	uint8_t dots = 0;
	uint8_t tmp[4] = {0, 0, 0, 0};
	bool digit = false;
	if (!address)
	{
		return false;
	}
	while (*address)
	{
		char c = *address++;
		if (c >= '0' && c <= '9')
		{
			acc = acc * 10 + (c - '0');
			digit = true;
			if (acc > 255)
			{
				return false;
			}
		}
		else if (c == '.')
		{
			if (dots == 3 || !digit)
			{
				return false;
			}
			tmp[dots++] = (uint8_t) acc;
			acc = 0;
			digit = false;
		}
		else
		{
			return false;
		}
	}
	if (dots != 3 || !digit)
	{
		return false;
	}
	tmp[3] = (uint8_t) acc;
	for (int i = 0; i < 4; i++)
	{
		b[i] = tmp[i];
	}
	return true;
}

String IPAddress::toString() const
{
	char buf[16];
	snprintf(buf, sizeof(buf), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
	return String(buf);
}

size_t IPAddress::printTo(Print& p) const
{
	return p.print(toString());
}
