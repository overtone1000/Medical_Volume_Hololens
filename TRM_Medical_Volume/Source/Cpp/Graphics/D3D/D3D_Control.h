#pragma once

#include "D3D_Engine.h"

#include "..\Win32\TRM_Win32_Helper.h" //include after because this will include windows.h which includes winsock.h

using namespace DirectX;

class D3D_Control : public D3D_Engine
{
public: 
	
	D3D_Control();
	~D3D_Control();

	bool Initialize(HWND main_window, WindowControls* parent, WindowObject::WindowObject_Params initial_parameters);

	bool SetConigWidthHeightFromWindowHandle();

	bool Resize(int left, int top, int width, int height);

protected:
	class Static_Control : public Control
	{
		virtual void HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
	};
	Static_Control static_control;
};