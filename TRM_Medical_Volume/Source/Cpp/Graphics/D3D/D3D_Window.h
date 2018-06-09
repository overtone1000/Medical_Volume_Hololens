#pragma once

#include "D3D_Engine.h"


using namespace DirectX;

class D3D_Window : public D3D_Engine
{
public: 
	
	D3D_Window();
	~D3D_Window();

	bool Initialize(HWND hwnd);

	bool SetConigWidthHeightFromWindowHandle();

	bool Resize();
};