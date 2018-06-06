#include "TRM_Win32.h"

std::wstring TRM::FileSystem::Exe_Dir()
{
	TCHAR dest[MAX_PATH];
	HMODULE hModule = GetModuleHandle(NULL);
	GetModuleFileName(hModule, dest, sizeof(dest));
	PathCchRemoveFileSpec(dest, sizeof(dest));
	std::wstring exe_dir(dest);
	exe_dir += L"\\";
	return exe_dir;
}
