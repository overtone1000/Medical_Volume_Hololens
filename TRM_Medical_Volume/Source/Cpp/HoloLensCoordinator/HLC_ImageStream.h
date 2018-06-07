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
	void Render(ID3D11DeviceContext* context);

private:
	ShaderSet color_shader;

	struct VertexType_col_2D
	{
		XMFLOAT2 position;
		XMFLOAT4 color;
	};
	Mesh<VertexType_col_2D> line_mesh;
	Mesh<VertexType_col_2D> tri_mesh;
};