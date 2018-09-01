#include "..\Common\TRM.h"

void TRM::Output::debug(std::string s)
{
	TRM::Output::odprintf(false, s.c_str());
}
void TRM::Output::console(std::string s)
{
	TRM::Output::odprintf(true, s.c_str());
}
void TRM::Output::odprintf(bool output_to_console, const char *format, ...)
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
void TRM::Output::debug_print_int(char* message, int val, int base=10)
{
	char buffer[33];
	char tosend[255];
	*tosend = '\0';
	strcat_s(tosend, message);
	_itoa_s(val, buffer, base);
	strcat_s(tosend, buffer);
	TRM::Output::debug(tosend);
}
*/

/*
std::string TRM::Strings::tostring(float val)
{
	std::ostringstream buff;
	buff << val;
	return buff.str();
}

std::string TRM::Strings::tostring(long long val)
{
	std::ostringstream buff;
	buff << val;
	return buff.str();
}
*/

std::string TRM::FileSystem::fullpath(WCHAR* relative_filename)
{
	std::string retval="";

	//not finished

	return retval;
}

bool TRM::FileSystem::fileexists(const CHAR * path)
{
	std::ifstream infile(path);
	//bool retval = infile.is_open();
	bool retval = infile.good() && infile.is_open();
	infile.close();
	return retval;
}



bool TRM::FileSystem::fileexists(const WCHAR* path)
{
	std::ifstream infile(path);
	//bool retval = infile.is_open();
	bool retval = infile.good() && infile.is_open();
	infile.close();
	return retval;
}

unsigned int TRM::FileSystem::filelength(std::wstring path)
{
	unsigned int retval;
	std::ifstream in(path, std::ifstream::ate | std::ifstream::binary);
	retval = in.tellg();
	in.close();
	return retval;
}

std::vector<char> TRM::FileSystem::file_to_array(std::wstring path)
{
	std::ifstream in(path, std::ifstream::ate | std::ifstream::binary);
	int length = in.tellg();

	std::vector<char> retval(length);

	in.seekg(0);
	in.read((char*)retval.data(), length);

	in.close();

	return retval;
}

void TRM::FileSystem::currentdirectory()
{
	char cCurrentPath[FILENAME_MAX];
	if (_getcwd(cCurrentPath, sizeof(cCurrentPath)))
	{
		cCurrentPath[sizeof(cCurrentPath) - 1] = '\0'; /* not really required */
		TRM::Output::console("The current working directory is %s" + TRM::Strings::tostring(cCurrentPath));
	}
}

long TRM::Time::millis()
{
	std::chrono::milliseconds ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch());
	return static_cast<long>(ms.count());
}


std::vector<std::string> TRM::FileSystem::files_in_directory(std::string directory)
{
	TRM::Output::debug("Finding files in directory.");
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

std::string TRM::Strings::utf8_encode(const std::wstring & wstr)
{
	if (wstr.empty()) return std::string();
	int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
	std::string strTo(size_needed, 0);
	WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
	return strTo;
}

std::wstring TRM::Strings::towstring(std::string o)
{
	std::wstring retval(o.length(), L' ');
	std::copy(o.begin(), o.end(), retval.begin());
	return retval;
}

std::string TRM::Strings::tostring(std::wstring o)
{
	return utf8_encode(o);
}

void TRM::Time::stopwatch::update()
{
	long thistime= TRM::Time::millis();
	if (running) { elapsed_time += thistime - last_update; }
	last_update = thistime;
}

void TRM::Time::stopwatch::start()
{
	update();
	running = true;
}

void TRM::Time::stopwatch::stop()
{
	update();
	running = false;
}

void TRM::Time::stopwatch::reset()
{
	update();
	elapsed_time = 0;
}

long TRM::Time::stopwatch::elapsed()
{
	update();
	return elapsed_time;
}
