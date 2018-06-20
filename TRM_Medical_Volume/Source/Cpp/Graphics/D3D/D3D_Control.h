#pragma once

#include "D3D_Engine.h"

#include "..\Win32\TRM_Win32_Helper.h" //include after because this will include windows.h which includes winsock.h

using namespace DirectX;

class D3D_Control : public D3D_Engine, public Control
{
public: 
	
	D3D_Control();
	~D3D_Control();

protected:
	bool Initialize(HWND main_window, WindowControls* parent, WindowObject::WindowObject_Params initial_parameters);

	bool Resize(int left, int top, int width, int height);

	bool SetConigWidthHeightFromWindowHandle();

	bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);

	UINT uIdSubclass = 0;

	static LRESULT CALLBACK MyWndProc(HWND hWnd, UINT msg,
		WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass,
		DWORD_PTR dwRefData);

	virtual LRESULT ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
};