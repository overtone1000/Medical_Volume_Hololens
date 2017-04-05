#pragma once
#include <d3d11.h>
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