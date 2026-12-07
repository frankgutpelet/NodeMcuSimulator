// NodeMCU-Simulator: Arduino-String mit derselben Schnittstelle wie im ESP8266-Core
#pragma once

#include <string>
#include <stdint.h>
#include <stddef.h>
#include "pgmspace.h"

class __FlashStringHelper;
class StringSumHelper;

class String
{
	public:
		String() {}
		String(const char* cstr) { if (cstr) s = cstr; }
		String(const char* cstr, unsigned int length) { if (cstr) s.assign(cstr, length); }
		String(const String& str) : s(str.s) {}
		String(String&& str) noexcept : s(std::move(str.s)) {}
		String(const __FlashStringHelper* str) { if (str) s = reinterpret_cast<const char*>(str); }
		String(const std::string& str) : s(str) {}
		explicit String(char c) { s.assign(1, c); }
		explicit String(unsigned char value, unsigned char base = 10);
		explicit String(int value, unsigned char base = 10);
		explicit String(unsigned int value, unsigned char base = 10);
		explicit String(long value, unsigned char base = 10);
		explicit String(unsigned long value, unsigned char base = 10);
		explicit String(long long value, unsigned char base = 10);
		explicit String(unsigned long long value, unsigned char base = 10);
		explicit String(float value, unsigned char decimalPlaces = 2);
		explicit String(double value, unsigned char decimalPlaces = 2);

		String& operator=(const String& rhs) { s = rhs.s; return *this; }
		String& operator=(String&& rhs) noexcept { s = std::move(rhs.s); return *this; }
		String& operator=(const char* cstr) { if (cstr) s = cstr; else s.clear(); return *this; }
		String& operator=(const __FlashStringHelper* str) { return *this = reinterpret_cast<const char*>(str); }
		String& operator=(char c) { s.assign(1, c); return *this; }

		bool reserve(unsigned int size) { s.reserve(size); return true; }
		unsigned int length() const { return (unsigned int) s.length(); }
		bool isEmpty() const { return s.empty(); }
		void clear() { s.clear(); }

		bool concat(const String& str) { s += str.s; return true; }
		bool concat(const char* cstr) { if (!cstr) return false; s += cstr; return true; }
		bool concat(const char* cstr, unsigned int length) { if (!cstr) return false; s.append(cstr, length); return true; }
		bool concat(const __FlashStringHelper* str) { return concat(reinterpret_cast<const char*>(str)); }
		bool concat(char c) { s += c; return true; }
		bool concat(unsigned char num) { return concat(String(num)); }
		bool concat(int num) { return concat(String(num)); }
		bool concat(unsigned int num) { return concat(String(num)); }
		bool concat(long num) { return concat(String(num)); }
		bool concat(unsigned long num) { return concat(String(num)); }
		bool concat(long long num) { return concat(String(num)); }
		bool concat(unsigned long long num) { return concat(String(num)); }
		bool concat(float num) { return concat(String(num)); }
		bool concat(double num) { return concat(String(num)); }

		template <typename T> String& operator+=(const T& rhs) { concat(rhs); return *this; }
		String& operator+=(const char* rhs) { concat(rhs); return *this; }

		int compareTo(const String& rhs) const { return s.compare(rhs.s); }
		bool equals(const String& rhs) const { return s == rhs.s; }
		bool equals(const char* cstr) const { return cstr ? s == cstr : s.empty(); }
		bool equalsIgnoreCase(const String& rhs) const;
		bool equalsConstantTime(const String& rhs) const { return equals(rhs); }
		bool operator==(const String& rhs) const { return equals(rhs); }
		bool operator==(const char* cstr) const { return equals(cstr); }
		bool operator!=(const String& rhs) const { return !equals(rhs); }
		bool operator!=(const char* cstr) const { return !equals(cstr); }
		bool operator<(const String& rhs) const { return s < rhs.s; }
		bool operator>(const String& rhs) const { return s > rhs.s; }
		bool operator<=(const String& rhs) const { return s <= rhs.s; }
		bool operator>=(const String& rhs) const { return s >= rhs.s; }

		bool startsWith(const String& prefix) const { return s.compare(0, prefix.s.size(), prefix.s) == 0 && s.size() >= prefix.s.size(); }
		bool startsWith(const String& prefix, unsigned int offset) const;
		bool endsWith(const String& suffix) const;

		char charAt(unsigned int index) const { return index < s.size() ? s[index] : 0; }
		void setCharAt(unsigned int index, char c) { if (index < s.size()) s[index] = c; }
		char operator[](unsigned int index) const { return charAt(index); }
		char& operator[](unsigned int index);
		void getBytes(unsigned char* buf, unsigned int bufsize, unsigned int index = 0) const;
		void toCharArray(char* buf, unsigned int bufsize, unsigned int index = 0) const { getBytes((unsigned char*) buf, bufsize, index); }
		const char* c_str() const { return s.c_str(); }
		char* begin() { return &s[0]; }
		char* end() { return &s[0] + s.size(); }
		const char* begin() const { return s.c_str(); }
		const char* end() const { return s.c_str() + s.size(); }

		int indexOf(char ch) const { return indexOf(ch, 0); }
		int indexOf(char ch, unsigned int fromIndex) const;
		int indexOf(const String& str) const { return indexOf(str, 0); }
		int indexOf(const String& str, unsigned int fromIndex) const;
		int lastIndexOf(char ch) const;
		int lastIndexOf(char ch, unsigned int fromIndex) const;
		int lastIndexOf(const String& str) const;
		int lastIndexOf(const String& str, unsigned int fromIndex) const;
		String substring(unsigned int beginIndex) const { return substring(beginIndex, length()); }
		String substring(unsigned int beginIndex, unsigned int endIndex) const;

		void replace(char find, char replace);
		void replace(const String& find, const String& replace);
		void remove(unsigned int index);
		void remove(unsigned int index, unsigned int count);
		void toLowerCase();
		void toUpperCase();
		void trim();

		long toInt() const;
		float toFloat() const;
		double toDouble() const;

		const std::string& std() const { return s; }

	protected:
		std::string s;
};

class StringSumHelper : public String
{
	public:
		StringSumHelper(const String& str) : String(str) {}
		StringSumHelper(String&& str) : String(std::move(str)) {}
		StringSumHelper(const char* p) : String(p) {}
};

StringSumHelper operator+(const String& lhs, const String& rhs);
StringSumHelper operator+(const String& lhs, const char* rhs);
StringSumHelper operator+(const char* lhs, const String& rhs);
StringSumHelper operator+(const String& lhs, const __FlashStringHelper* rhs);
StringSumHelper operator+(const String& lhs, char rhs);
StringSumHelper operator+(char lhs, const String& rhs);
StringSumHelper operator+(const String& lhs, unsigned char rhs);
StringSumHelper operator+(const String& lhs, int rhs);
StringSumHelper operator+(const String& lhs, unsigned int rhs);
StringSumHelper operator+(const String& lhs, long rhs);
StringSumHelper operator+(const String& lhs, unsigned long rhs);
StringSumHelper operator+(const String& lhs, long long rhs);
StringSumHelper operator+(const String& lhs, unsigned long long rhs);
StringSumHelper operator+(const String& lhs, float rhs);
StringSumHelper operator+(const String& lhs, double rhs);

inline bool operator==(const char* lhs, const String& rhs) { return rhs.equals(lhs); }
inline bool operator!=(const char* lhs, const String& rhs) { return !rhs.equals(lhs); }

String operator"" _str(const char* s, size_t len);
