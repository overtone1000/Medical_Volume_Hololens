#pragma once

#include "D3D_Window.h"
#include "..\Common\ShaderSet.h"

class D3D_ImageStream : public D3D_Window
{
public: 
	D3D_ImageStream();
	~D3D_ImageStream();

	bool Initialize(HWND hwnd);

	void Update();
	void Render();

private:
	ShaderSet color_shader;
};