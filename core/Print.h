#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "WString.h"
#include "Printable.h"

class Print
{
	public:
		constexpr Print() {}
		virtual ~Print() {}

		int getWriteError() { return writeError; }
		void clearWriteError() { writeError = 0; }

		virtual size_t write(uint8_t c) = 0;
		virtual size_t write(const uint8_t* buffer, size_t size);
		size_t write(const char* str) { return str ? write((const uint8_t*) str, strlen(str)) : 0; }
		size_t write(const char* buffer, size_t size) { return write((const uint8_t*) buffer, size); }
		size_t write(char c) { return write((uint8_t) c); }
		size_t write(int c) { return write((uint8_t) c); }
		size_t write(unsigned int c) { return write((uint8_t) c); }
		size_t write(long c) { return write((uint8_t) c); }
		size_t write(unsigned long c) { return write((uint8_t) c); }
		virtual int availableForWrite() { return 0; }
		virtual void flush() {}

		size_t printf(const char* format, ...) __attribute__((format(printf, 2, 3)));
		size_t printf_P(const char* format, ...) __attribute__((format(printf, 2, 3)));

		size_t print(const __FlashStringHelper* s);
		size_t print(const String& s);
		size_t print(const char s[]);
		size_t print(char c);
		size_t print(unsigned char n, int base = 10);
		size_t print(int n, int base = 10);
		size_t print(unsigned int n, int base = 10);
		size_t print(long n, int base = 10);
		size_t print(unsigned long n, int base = 10);
		size_t print(long long n, int base = 10);
		size_t print(unsigned long long n, int base = 10);
		size_t print(double n, int digits = 2);
		size_t print(const Printable& p);

		size_t println(const __FlashStringHelper* s);
		size_t println(const String& s);
		size_t println(const char s[]);
		size_t println(char c);
		size_t println(unsigned char n, int base = 10);
		size_t println(int n, int base = 10);
		size_t println(unsigned int n, int base = 10);
		size_t println(long n, int base = 10);
		size_t println(unsigned long n, int base = 10);
		size_t println(long long n, int base = 10);
		size_t println(unsigned long long n, int base = 10);
		size_t println(double n, int digits = 2);
		size_t println(const Printable& p);
		size_t println(void);

	protected:
		void setWriteError(int err = 1) { writeError = err; }

	private:
		int writeError = 0;
		size_t printNumber(unsigned long long n, uint8_t base);
		size_t printSigned(long long n, int base);
};
