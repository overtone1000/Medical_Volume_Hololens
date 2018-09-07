#pragma once

#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <windows.h>
#include <string>
#include <direct.h>
#include <chrono>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>

#include "Pathcch.h"
#pragma comment(lib,"Pathcch.lib")

namespace TRM
{
	namespace Output
	{
		//void odprintf(std::string s); //__cdecl
		void debug(std::string s);
		void console(std::string s);
		void odprintf(bool output_to_console, const char *format, ...); //__cdecl	
	}

	namespace Strings
	{
		// Convert a wide Unicode string to an UTF8 string
		std::string utf8_encode(const std::wstring &wstr);

		std::wstring towstring(std::string o);

		std::string tostring(std::wstring o);
		
		template<typename T>
		std::wstring towstring(T o)
		{
			std::wostringstream buff;
			buff << o;
			return buff.str();
		}

		template<typename T>
		std::string tostring(T o)
		{
			std::ostringstream buff;
			buff << o;
			return buff.str();
		}

		template<typename T>
		std::string tohex(T n)
		{
			std::stringstream stream;
			stream << std::hex << n;
			std::string retval(stream.str());
			while(retval.length() < (sizeof(n) * 2))
			{
				retval = "0" + retval;
			}
			retval = "0x" + retval;
			return retval;
		}
	}

	namespace FileSystem
	{
		std::string fullpath(WCHAR* relative_filename);
		bool fileexists(const CHAR * path);
		bool fileexists(const WCHAR * path);
		unsigned int filelength(std::wstring path);
		std::vector<char> file_to_array(std::wstring path);
		void currentdirectory();
		std::vector<std::string> files_in_directory(std::string directory);
	}

	namespace Time
	{
		long millis();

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
		class TimeTransition
		{
		private:
			T last_time = 0;
			float action_length = 0;
			bool forward = false; //start off
		public:
			TimeTransition<typename T>(T new_action_length)
			{
				Set_ActionLength(new_action_length);
			}
			void Set_ActionLength(T new_action_length)
			{
				action_length = (float)new_action_length;
			}
			void StartForwardAction(T current_nanos)
			{
				forward = true;
				last_time = current_nanos;
			}
			void StartReverseAction(T current_nanos)
			{
				forward = false;
				last_time = current_nanos;
			}
			float Linear_Progress(T current_nanos)
			{
				float retval = ((float)((current_nanos)-(last_time))) / action_length;
				if (!forward) { retval = 1.0f - retval; }
				if (retval > 1.0f) { retval = 1.0f; }
				if (retval < 0.0f) { retval = 0.0f; }
				return retval;
			}
			float Sinusoidal_Progress(T current_nanos)
			{
				return (1.0f - cos(XM_PI*(Linear_Progress(current_nanos)))) / 2.0f;
			}
		};
	}
	
	namespace Collections
	{
		template<typename T>
		bool vector_contains_member(std::vector<T> vector, T checkval)
		{
			for (T & thisval : vector) {
				if (thisval == checkval)
				{
					return true;
				}
			}
			return false;
		}
	}

	namespace Math
	{
		template<typename T>
		T clamp(T input, T min_val, T max_val)
		{
			T retval = input;
			if (min_val > retval)
			{
				retval = min_val;
			}
			if (max_val < retval)
			{
				retval = max_val;
			}
			return retval;
		}
	}
};

