#include "pch.h"
#include "DebugRenderer.h"

DebugRenderer::DebugRenderer() :
	mesh_cursors(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_NONE)
{
}

DebugRenderer::~DebugRenderer()
{
}

void DebugRenderer::Clear()
{
	vertices.clear();
	indices.clear();
}

void DebugRenderer::AddCursor(XMFLOAT3 position, float size, XMFLOAT4 color)
{
	unsigned int startcount = vertices.size();

	VertexType_col vert;
	vert.color = color;
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(-size, 0, 0));
	vertices.push_back(vert);
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(size, 0, 0));
	vertices.push_back(vert);
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(0, -size, 0));
	vertices.push_back(vert);
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(0, size, 0));
	vertices.push_back(vert);
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(0, 0, -size));
	vertices.push_back(vert);
	vert.position = TRM::DXMathHelper::xmfloat3_component_add(position, XMFLOAT3(0, 0, size));
	vertices.push_back(vert);

	indices.push_back(startcount);
	indices.push_back(startcount + 1);
	indices.push_back(startcount + 2);
	indices.push_back(startcount + 3);
	indices.push_back(startcount + 4);
	indices.push_back(startcount + 5);
}

void DebugRenderer::AddCurve(std::vector<XMFLOAT3> positions, XMFLOAT4 color)
{
	unsigned int currentindex = vertices.size();

	VertexType_col vert;
	vert.color = color;
	for (auto it = positions.begin(); it != positions.end(); it++)
	{
		vert.position = *it;
		vertices.push_back(vert);
		indices.push_back(currentindex++);
	}
}

void DebugRenderer::FinalizeMesh(ID3D11Device * device)
{
	mesh_cursors.Update(device, vertices, indices);
}

void DebugRenderer::Render(ID3D11DeviceContext * devicecontext, int indexedcount)
{
	mesh_cursors.Render(devicecontext, indexedcount);
}
