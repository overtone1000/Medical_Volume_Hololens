#include "pch.h"
#include "TRM_utils.h"
#include <sstream>

void TRM_utils::debug(std::string s)
{
	TRM_utils::odprintf(s.c_str(), false);
}
void TRM_utils::console(std::string s)
{
	TRM_utils::odprintf(s.c_str(), true);
}
void TRM_utils::odprintf(const char *format, bool output_to_console)
{
	char    buf[4096], *p = buf;
	va_list args;
	int     n;

	va_start(args, format);
	n = _vsnprintf_s(p, sizeof buf - 3, sizeof buf - 3 + 1, format, args); // buf-3 is room for CR/LF/NUL
	va_end(args);

	p += (n < 0) ? sizeof buf - 3 : n;

	while (p > buf  &&  isspace(p[-1]))
		*--p = '\0';

	*p++ = '\r';
	*p++ = '\n';
	*p = '\0';

	if (output_to_console) { std::cout << buf; }

	OutputDebugStringA(buf);
}

/*
void TRM_utils::debug_print_int(char* message, int val, int base=10)
{
	char buffer[33];
	char tosend[255];
	*tosend = '\0';
	strcat_s(tosend, message);
	_itoa_s(val, buffer, base);
	strcat_s(tosend, buffer);
	TRM_utils::debug(tosend);
}
*/

/*
std::string TRM_utils::tostring(float val)
{
	std::ostringstream buff;
	buff << val;
	return buff.str();
}

std::string TRM_utils::tostring(long long val)
{
	std::ostringstream buff;
	buff << val;
	return buff.str();
}
*/

std::string TRM_utils::fullpath(char* relative_filename)
{
	std::string retval="";

	//not finished

	return retval;
}



bool TRM_utils::fileexists(const char* path)
{
	std::ifstream infile(path);
	//bool retval = infile.is_open();
	bool retval = infile.good() && infile.is_open();
	infile.close();
	return retval;
}

void TRM_utils::currentdirectory()
{
	char cCurrentPath[FILENAME_MAX];
	if (_getcwd(cCurrentPath, sizeof(cCurrentPath)))
	{
		cCurrentPath[sizeof(cCurrentPath) - 1] = '\0'; /* not really required */
		console("The current working directory is %s" + tostring(cCurrentPath));
	}
}

long TRM_utils::millis()
{
	std::chrono::milliseconds ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch());
	return static_cast<long>(ms.count());
}


std::vector<std::string> TRM_utils::files_in_directory(std::string directory)
{
	TRM_utils::debug("Finding files in directory.");
	std::vector<std::string> retval;
	
	
	WIN32_FIND_DATA FindFileData;
	HANDLE hFind;

#ifdef UNICODE
	std::wstring stemp = std::wstring(directory.begin(), directory.end());
	LPCWSTR sw = stemp.c_str();
#else
	std::string stemp = std::string(directory.begin(), directory.end());
	LPCSTR sw = stemp.c_str();
#endif

	char ch[260];
	char DefChar = ' ';
	
	hFind = INVALID_HANDLE_VALUE;
#ifdef FindFirstFile
	hFind = FindFirstFile(sw, &FindFileData);
#endif
	if (hFind == INVALID_HANDLE_VALUE)
	{
		printf("FindFirstFile failed (%d)\n", GetLastError());
		return retval;
	}
	else
	{
#ifdef UNICODE
		WideCharToMultiByte(CP_ACP, 0, FindFileData.cFileName, -1, ch, 260, &DefChar, NULL);
		retval.push_back(std::string(ch));
#else
		retval.push_back(FindFileData.cFileName);
#endif
	}

	while (FindNextFile(hFind, &FindFileData) != 0)
	{
#ifdef UNICODE
		WideCharToMultiByte(CP_ACP, 0, FindFileData.cFileName, -1, ch, 260, &DefChar, NULL);
		retval.push_back(std::string(ch));
#else
		retval.push_back(FindFileData.cFileName);
#endif
	}

	FindClose(hFind);

	//. and .. file names are useless. They're always first, so remove them.
	while (retval.size() > 0 && (retval[0] == "." || retval[0] == ".."))
	{
		retval.erase(retval.begin());
	}

	return retval;
}

std::string TRM_utils::utf8_encode(const std::wstring & wstr)
{
	if (wstr.empty()) return std::string();
	int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
	std::string strTo(size_needed, 0);
	WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
	return strTo;
}

std::wstring TRM_utils::towstring(std::string o)
{
	std::wstring retval(o.length(), L' ');
	std::copy(o.begin(), o.end(), retval.begin());
	return retval;
}

void TRM_utils::stopwatch::update()
{
	long thistime= TRM_utils::millis();
	if (running) { elapsed_time += thistime - last_update; }
	last_update = thistime;
}

void TRM_utils::stopwatch::start()
{
	update();
	running = true;
}

void TRM_utils::stopwatch::stop()
{
	update();
	running = false;
}

void TRM_utils::stopwatch::reset()
{
	update();
	elapsed_time = 0;
}

long TRM_utils::stopwatch::elapsed()
{
	update();
	return elapsed_time;
}
