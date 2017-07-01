#pragma once

#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include "windows.h"
#include <string>
#include <direct.h>
#include <chrono>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>

namespace TRM_utils
{
	//void odprintf(std::string s); //__cdecl
	void debug(std::string s);
	void console(std::string s);
	void odprintf(const char *format, bool output_to_console=false); //__cdecl	
	//void debug_print_int(char * message, int val, int base);
	//std::string tostring(float val);
	//std::string tostring(long long val);
	std::string fullpath(char* relative_filename);
	bool fileexists(const char * path);
	void currentdirectory();
	long millis();
	std::vector<std::string> files_in_directory(std::string directory);
	
	// Convert a wide Unicode string to an UTF8 string
	std::string utf8_encode(const std::wstring &wstr);

	class stopwatch
	{
	private:
		long elapsed_time = 0;
		long last_update = 0;
		bool running = false;
		void update();
	public:
		void start();
		void stop();
		void reset();
		long elapsed();
	};
	
	template<typename T>
	bool vector_contains_member(std::vector<T> vector, T checkval)
	{
		for (T & thisval : vector) {
			if(thisval==checkval)
			{
				return true;
			}
		}
		return false;
	}
	
	template<typename T>
	std::string tostring(T o)
	{
		std::ostringstream buff;
		buff << o;
		return buff.str();
	}
};

