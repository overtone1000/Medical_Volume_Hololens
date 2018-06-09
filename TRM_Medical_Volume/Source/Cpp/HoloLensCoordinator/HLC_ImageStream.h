#pragma once

#include "DirectXMath.h"
#include "..\Graphics\Common\ShaderSet.h"
#include "..\Graphics\Common\Mesh.h"

#include "..\Win32\TRM_Win32.h"

using namespace DirectX;

class HLC_ImageStream
{
public: 
	HLC_ImageStream();
	~HLC_ImageStream();

	void ReleaseResources();

	bool Initialize(ID3D11Device* device);

	void Update(ID3D11Device* device);
	void Render(ID3D11DeviceContext* context, ID3D11Buffer* projection_matrices);
	void Resize(int width, int height);
private:
	ShaderSet color_shader;

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};

	Mesh<VertexType_col> tri_mesh;

	//Resizing
	bool resize = true;
	int window_width = 1;
	int window_height = 1;
	//These are temporary and should later be replaced.
	int image_width=200;
	int image_height=400;
};