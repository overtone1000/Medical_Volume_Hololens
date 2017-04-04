#pragma once
#include <d3d11_4.h>
#include <vector>

class MeshObjects
{
public:
	ID3D11Buffer* vertexBuffer;
	ID3D11Buffer* indexBuffer;
	int vertexCount;
	int indexCount;
	void Release();
};