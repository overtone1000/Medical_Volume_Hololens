#include "pch.h"
#include "MeshObjects.h"

void MeshObjects::Release()
{
	if (vertexBuffer != nullptr) { vertexBuffer->Release(); vertexBuffer=nullptr; }
	if (indexBuffer != nullptr) { indexBuffer->Release(); indexBuffer=nullptr; }
}