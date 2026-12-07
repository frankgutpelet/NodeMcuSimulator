#pragma once
#include <stddef.h>

class Print;

class Printable
{
	public:
		constexpr Printable() {}
		virtual ~Printable() {}
		virtual size_t printTo(Print& p) const = 0;
};
