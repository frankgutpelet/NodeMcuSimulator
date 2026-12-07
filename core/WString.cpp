#include "Arduino.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

static std::string numToString(unsigned long long v, unsigned char base, bool negative)
{
	if (base < 2 || base > 36)
	{
		base = 10;
	}
	char buf[72];
	int i = sizeof(buf) - 1;
	buf[i] = 0;
	do
	{
		int d = (int) (v % base);
		buf[--i] = (char) (d < 10 ? '0' + d : 'a' + d - 10);
		v /= base;
	} while (v && i > 1);
	if (negative)
	{
		buf[--i] = '-';
	}
	return std::string(&buf[i]);
}

static std::string signedToString(long long v, unsigned char base)
{
	// wie im Arduino-Core: nur Basis 10 mit Vorzeichen, sonst Zweierkomplement
	if (base == 10 && v < 0)
	{
		return numToString((unsigned long long) (-(v + 1)) + 1, base, true);
	}
	return numToString((unsigned long long) v, base, false);
}

static std::string floatToString(double v, unsigned char decimals)
{
	char buf[64];
	dtostrf(v, 1, decimals, buf);
	return std::string(buf);
}

String::String(unsigned char value, unsigned char base) : s(numToString(value, base, false)) {}
String::String(int value, unsigned char base) : s(base == 10 ? signedToString(value, base) : numToString((unsigned int) value, base, false)) {}
String::String(unsigned int value, unsigned char base) : s(numToString(value, base, false)) {}
String::String(long value, unsigned char base) : s(base == 10 ? signedToString(value, base) : numToString((unsigned long) value, base, false)) {}
String::String(unsigned long value, unsigned char base) : s(numToString(value, base, false)) {}
String::String(long long value, unsigned char base) : s(signedToString(value, base)) {}
String::String(unsigned long long value, unsigned char base) : s(numToString(value, base, false)) {}
String::String(float value, unsigned char decimalPlaces) : s(floatToString(value, decimalPlaces)) {}
String::String(double value, unsigned char decimalPlaces) : s(floatToString(value, decimalPlaces)) {}

bool String::equalsIgnoreCase(const String& rhs) const
{
	if (s.size() != rhs.s.size())
	{
		return false;
	}
	for (size_t i = 0; i < s.size(); i++)
	{
		if (tolower((unsigned char) s[i]) != tolower((unsigned char) rhs.s[i]))
		{
			return false;
		}
	}
	return true;
}

bool String::startsWith(const String& prefix, unsigned int offset) const
{
	if (offset > s.size() || prefix.s.size() > s.size() - offset)
	{
		return false;
	}
	return s.compare(offset, prefix.s.size(), prefix.s) == 0;
}

bool String::endsWith(const String& suffix) const
{
	if (suffix.s.size() > s.size())
	{
		return false;
	}
	return s.compare(s.size() - suffix.s.size(), suffix.s.size(), suffix.s) == 0;
}

char& String::operator[](unsigned int index)
{
	static char dummy;
	if (index >= s.size())
	{
		dummy = 0;
		return dummy;
	}
	return s[index];
}

void String::getBytes(unsigned char* buf, unsigned int bufsize, unsigned int index) const
{
	if (!bufsize || !buf)
	{
		return;
	}
	if (index >= s.size())
	{
		buf[0] = 0;
		return;
	}
	unsigned int n = bufsize - 1;
	if (n > s.size() - index)
	{
		n = (unsigned int) (s.size() - index);
	}
	memcpy(buf, s.data() + index, n);
	buf[n] = 0;
}

int String::indexOf(char ch, unsigned int fromIndex) const
{
	if (fromIndex >= s.size())
	{
		return -1;
	}
	size_t p = s.find(ch, fromIndex);
	return p == std::string::npos ? -1 : (int) p;
}

int String::indexOf(const String& str, unsigned int fromIndex) const
{
	if (fromIndex >= s.size())
	{
		return -1;
	}
	size_t p = s.find(str.s, fromIndex);
	return p == std::string::npos ? -1 : (int) p;
}

int String::lastIndexOf(char ch) const
{
	size_t p = s.rfind(ch);
	return p == std::string::npos ? -1 : (int) p;
}

int String::lastIndexOf(char ch, unsigned int fromIndex) const
{
	if (fromIndex >= s.size())
	{
		return -1;
	}
	size_t p = s.rfind(ch, fromIndex);
	return p == std::string::npos ? -1 : (int) p;
}

int String::lastIndexOf(const String& str) const
{
	size_t p = s.rfind(str.s);
	return p == std::string::npos ? -1 : (int) p;
}

int String::lastIndexOf(const String& str, unsigned int fromIndex) const
{
	if (str.s.size() == 0 || str.s.size() > s.size() || fromIndex >= s.size())
	{
		return -1;
	}
	size_t p = s.rfind(str.s, fromIndex);
	return p == std::string::npos ? -1 : (int) p;
}

String String::substring(unsigned int left, unsigned int right) const
{
	if (left > right)
	{
		std::swap(left, right);
	}
	if (left >= s.size())
	{
		return String();
	}
	if (right > s.size())
	{
		right = (unsigned int) s.size();
	}
	return String(s.substr(left, right - left));
}

void String::replace(char find, char replace)
{
	std::replace(s.begin(), s.end(), find, replace);
}

void String::replace(const String& find, const String& replace)
{
	if (find.s.empty())
	{
		return;
	}
	std::string out;
	size_t pos = 0;
	size_t hit;
	while ((hit = s.find(find.s, pos)) != std::string::npos)
	{
		out.append(s, pos, hit - pos);
		out += replace.s;
		pos = hit + find.s.size();
	}
	out.append(s, pos, std::string::npos);
	s.swap(out);
}

void String::remove(unsigned int index)
{
	if (index < s.size())
	{
		s.erase(index);
	}
}

void String::remove(unsigned int index, unsigned int count)
{
	if (index < s.size())
	{
		s.erase(index, count);
	}
}

void String::toLowerCase()
{
	for (auto& c : s)
	{
		c = (char) tolower((unsigned char) c);
	}
}

void String::toUpperCase()
{
	for (auto& c : s)
	{
		c = (char) toupper((unsigned char) c);
	}
}

void String::trim()
{
	size_t b = 0;
	while (b < s.size() && isspace((unsigned char) s[b]))
	{
		b++;
	}
	size_t e = s.size();
	while (e > b && isspace((unsigned char) s[e - 1]))
	{
		e--;
	}
	s = s.substr(b, e - b);
}

long String::toInt() const
{
	return atol(s.c_str());
}

float String::toFloat() const
{
	return (float) atof(s.c_str());
}

double String::toDouble() const
{
	return atof(s.c_str());
}

StringSumHelper operator+(const String& lhs, const String& rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, const char* rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const char* lhs, const String& rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, const __FlashStringHelper* rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, char rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(char lhs, const String& rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, unsigned char rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, int rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, unsigned int rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, long rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, unsigned long rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, long long rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, unsigned long long rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, float rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }
StringSumHelper operator+(const String& lhs, double rhs) { String r(lhs); r.concat(rhs); return StringSumHelper(std::move(r)); }

String operator"" _str(const char* s, size_t len)
{
	return String(s, (unsigned int) len);
}
