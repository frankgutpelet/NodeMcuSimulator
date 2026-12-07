#pragma once

#include "Print.h"

class Stream : public Print
{
	public:
		constexpr Stream() {}
		virtual int available() = 0;
		virtual int read() = 0;
		virtual int peek() = 0;

		void setTimeout(unsigned long timeout) { _timeout = timeout; }
		unsigned long getTimeout() const { return _timeout; }

		bool find(const char* target);
		bool find(const char* target, size_t length);
		bool find(char target) { char t[2] = {target, 0}; return find(t); }
		bool findUntil(const char* target, const char* terminator);

		long parseInt();
		float parseFloat();

		virtual size_t readBytes(char* buffer, size_t length);
		size_t readBytes(uint8_t* buffer, size_t length) { return readBytes((char*) buffer, length); }
		size_t readBytesUntil(char terminator, char* buffer, size_t length);
		size_t readBytesUntil(char terminator, uint8_t* buffer, size_t length) { return readBytesUntil(terminator, (char*) buffer, length); }
		virtual String readString();
		String readStringUntil(char terminator);

	protected:
		unsigned long _timeout = 1000;
		int timedRead();
		int timedPeek();
};
