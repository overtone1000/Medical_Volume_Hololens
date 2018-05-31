#pragma once
 
#include "d3d11_1.h"
#include "DirectXMath.h"
#include "..\..\D3D\DXMathHelper.h"
#include "Mesh.h"

using namespace DirectX;

class DebugRenderer
{
public:
	DebugRenderer();
	~DebugRenderer();
	void Clear();
	void AddCursor(XMFLOAT3 position, float size, XMFLOAT4 color);
	void AddCurve(std::vector<XMFLOAT3> positions, XMFLOAT4 color);
	void FinalizeMesh(ID3D11Device* device);
	void Render(ID3D11DeviceContext* devicecontext, int indexedcount);
private:
	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};
	std::vector<VertexType_col> vertices;
	std::vector<unsigned long> indices;
	Mesh<VertexType_col> mesh_cursors;
};