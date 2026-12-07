#include "Arduino.h"
#include <stdarg.h>
#include <vector>

size_t Print::write(const uint8_t* buffer, size_t size)
{
	size_t n = 0;
	while (size--)
	{
		if (write(*buffer++))
		{
			n++;
		}
		else
		{
			break;
		}
	}
	return n;
}

static size_t vprintTo(Print& p, const char* format, va_list arg)
{
	char buf[128];
	va_list copy;
	va_copy(copy, arg);
	int len = vsnprintf(buf, sizeof(buf), format, copy);
	va_end(copy);
	if (len < 0)
	{
		return 0;
	}
	if ((size_t) len < sizeof(buf))
	{
		return p.write((const uint8_t*) buf, len);
	}
	std::vector<char> big(len + 1);
	vsnprintf(big.data(), big.size(), format, arg);
	return p.write((const uint8_t*) big.data(), len);
}

size_t Print::printf(const char* format, ...)
{
	va_list arg;
	va_start(arg, format);
	size_t n = vprintTo(*this, format, arg);
	va_end(arg);
	return n;
}

size_t Print::printf_P(const char* format, ...)
{
	va_list arg;
	va_start(arg, format);
	size_t n = vprintTo(*this, format, arg);
	va_end(arg);
	return n;
}

size_t Print::printNumber(unsigned long long n, uint8_t base)
{
	char buf[8 * sizeof(n) + 1];
	char* str = &buf[sizeof(buf) - 1];
	*str = 0;
	if (base < 2)
	{
		base = 10;
	}
	do
	{
		char c = (char) (n % base);
		n /= base;
		*--str = c < 10 ? c + '0' : c + 'A' - 10;
	} while (n);
	return write(str);
}

size_t Print::printSigned(long long n, int base)
{
	if (base == 0)
	{
		return write((uint8_t) n);
	}
	if (base == 10 && n < 0)
	{
		size_t t = print('-');
		return t + printNumber((unsigned long long) (-(n + 1)) + 1, 10);
	}
	return printNumber((unsigned long long) n, (uint8_t) base);
}

size_t Print::print(const __FlashStringHelper* s) { return write(reinterpret_cast<const char*>(s)); }
size_t Print::print(const String& s) { return write((const uint8_t*) s.c_str(), s.length()); }
size_t Print::print(const char s[]) { return write(s); }
size_t Print::print(char c) { return write((uint8_t) c); }
size_t Print::print(unsigned char n, int base) { return base == 0 ? write(n) : printNumber(n, (uint8_t) base); }
size_t Print::print(int n, int base) { return base == 10 ? printSigned(n, base) : (base == 0 ? write((uint8_t) n) : printNumber((unsigned int) n, (uint8_t) base)); }
size_t Print::print(unsigned int n, int base) { return base == 0 ? write((uint8_t) n) : printNumber(n, (uint8_t) base); }
size_t Print::print(long n, int base) { return base == 10 ? printSigned(n, base) : (base == 0 ? write((uint8_t) n) : printNumber((unsigned long) n, (uint8_t) base)); }
size_t Print::print(unsigned long n, int base) { return base == 0 ? write((uint8_t) n) : printNumber(n, (uint8_t) base); }
size_t Print::print(long long n, int base) { return printSigned(n, base); }
size_t Print::print(unsigned long long n, int base) { return base == 0 ? write((uint8_t) n) : printNumber(n, (uint8_t) base); }
size_t Print::print(const Printable& p) { return p.printTo(*this); }

size_t Print::print(double n, int digits)
{
	if (std::isnan(n)) return print("nan");
	if (std::isinf(n)) return print("inf");
	if (n > 4294967040.0) return print("ovf");
	if (n < -4294967040.0) return print("ovf");
	char buf[64];
	dtostrf(n, 1, (unsigned char) (digits < 0 ? 0 : digits), buf);
	return write(buf);
}

size_t Print::println(void) { return write("\r\n"); }
size_t Print::println(const __FlashStringHelper* s) { size_t n = print(s); return n + println(); }
size_t Print::println(const String& s) { size_t n = print(s); return n + println(); }
size_t Print::println(const char s[]) { size_t n = print(s); return n + println(); }
size_t Print::println(char c) { size_t n = print(c); return n + println(); }
size_t Print::println(unsigned char v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(int v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(unsigned int v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(long v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(unsigned long v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(long long v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(unsigned long long v, int base) { size_t n = print(v, base); return n + println(); }
size_t Print::println(double v, int digits) { size_t n = print(v, digits); return n + println(); }
size_t Print::println(const Printable& p) { size_t n = print(p); return n + println(); }
