#pragma once

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#include "D3D_Engine.h"




using namespace DirectX;

class D3D_Window : public D3D_Engine
{
public: 
	
	D3D_Window();
	~D3D_Window();

	bool Initialize(HWND hwnd);

	void Resize();
};