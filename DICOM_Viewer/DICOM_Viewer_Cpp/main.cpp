#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <tchar.h>

#include "main.h"
#include "core.h" //This had to be added to the "additional includes" of the project properties.

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR pScmdline, int iCmdshow)
{
	core* programcore;
	bool result;

	// Create the system object.
	programcore = new core;
	if (!programcore)
	{
		return 0;
	}

	// Initialize_Components and run the system object.
	result = programcore->Initialize();
	if (result)
	{
		programcore->Run();
	}

	// Shutdown and release the system object.
	programcore->Shutdown();
	delete programcore;
	programcore = NULL;

	return 0;
}

main::main()
{
}

main::~main()
{
}