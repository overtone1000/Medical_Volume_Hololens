#pragma once

#ifdef CORE_EXPORTS
#define CORE_API __declspec(dllexport) 
#else
#define CORE_API __declspec(dllimport) 
#endif

/*
#ifndef _CORE_H_
#define _CORE_H_

#define WIN32_LEAN_AND_MEAN
*/

#include <windows.h>

#include "user_input_manager.h"
#include "graphics_manager.h"

class core
{
public:
	CORE_API core();
	CORE_API core(const core&);
	CORE_API ~core();

	bool CORE_API Initialize(); //Called first
	void CORE_API Run(); //Called second
	void CORE_API Shutdown(); //Called third

	LRESULT CALLBACK MessageHandler(HWND, UINT, WPARAM, LPARAM);

private:
	bool Frame();
	void InitializeWindows(int&, int&);
	void ShutdownWindows();

	LPCWSTR m_applicationName;
	HINSTANCE m_hinstance;
	HWND m_hwnd;

	user_input_manager* m_Input;
	graphics_manager* m_Graphics;
};

static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

static core* ApplicationHandle = NULL;

//#endif