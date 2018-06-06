#pragma once

#include "D3D_Window.h"
#include "..\Common\ShaderSet.h"
#include "..\Common\Mesh.h"

#include "..\Win32\TRM_Win32.h"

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

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};
	Mesh<VertexType_col> line_mesh;
	Mesh<VertexType_col> tri_mesh;
};