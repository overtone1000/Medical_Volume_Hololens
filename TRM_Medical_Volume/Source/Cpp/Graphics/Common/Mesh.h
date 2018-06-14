#pragma once
#include <d3d11_1.h>
#include <vector>
#include <mutex>
#include "MeshObjects.h"

template<typename VertexType> class Mesh
{
public:
	//Mesh(D3D_PRIMITIVE_TOPOLOGY topology);
	Mesh(D3D_PRIMITIVE_TOPOLOGY topology, D3D11_CULL_MODE cullmode);
	~Mesh();

	bool Update(ID3D11Device * device, std::vector<VertexType> vertices, std::vector<unsigned long> indices);
	//bool AddUpdate(ID3D11Device * device, std::vector<VertexType> vertices, std::vector<unsigned long> indices);
	bool Update(ID3D11Device * device, VertexType* vertices, int vertex_count, unsigned long* indices, int index_count);
	void Clear();
	void Render(ID3D11DeviceContext * deviceContext, int indexed_count);
	void Release();
	MeshObjects GetMeshObjects();
	int GetVertexStride();
	std::mutex buffer_mutex;
	bool rendering_on = true;
private:
	D3D11_CULL_MODE cm = D3D11_CULL_MODE::D3D11_CULL_BACK;
	//bool Update(ID3D11Device* device);
	//std::vector<VertexType> vertex_vector;
	//std::vector<unsigned long> index_vector;
	MeshObjects* mo = nullptr;
	ID3D11RasterizerState *rsstate = nullptr;
	bool initialized = false;
	D3D_PRIMITIVE_TOPOLOGY top;
	bool empty_mesh;
};

template<typename VertexType>
inline Mesh<VertexType>::Mesh(D3D_PRIMITIVE_TOPOLOGY topology, D3D11_CULL_MODE cullmode)
{
	top = topology;
	cm = cullmode;
}

/*
template<typename VertexType>
inline Mesh<VertexType>::Mesh(Mesh<VertexType>& mesh)
{
	this->top = mesh->top; //Just do an incomplete shallow copy for now
}
*/

template<typename VertexType>
inline Mesh<VertexType>::~Mesh()
{
	Release();
}

template<typename VertexType>
inline void Mesh<VertexType>::Release()
{
	if (mo != nullptr) { 
		mo->Release(); 
	}
}

template<typename VertexType>
inline MeshObjects Mesh<VertexType>::GetMeshObjects()
{
	return *mo;
}

template<typename VertexType>
inline int Mesh<VertexType>::GetVertexStride()
{
	return sizeof(VertexType);
}

template<typename VertexType>
inline bool Mesh<VertexType>::Update(ID3D11Device * device, std::vector<VertexType> vertices, std::vector<unsigned long> indices)
{

	bool retval = true;
	if (!initialized)
	{

		D3D11_RASTERIZER_DESC desc;

		//Default
		desc.FillMode = D3D11_FILL_SOLID;
		desc.CullMode = cm;
		desc.FrontCounterClockwise = false;
		desc.DepthBias = 0;
		desc.DepthBiasClamp = 0.0f;
		desc.DepthClipEnable = true;
		desc.ScissorEnable = FALSE;
		desc.MultisampleEnable = false;
		desc.AntialiasedLineEnable = false;
		desc.SlopeScaledDepthBias = 0.0f;

		device->CreateRasterizerState(&desc, &rsstate);

		initialized = true;
	}

	if (vertices.size() <= 0 || indices.size() <= 0)
	{
		empty_mesh = true;
		return false;
	}
	else
	{
		empty_mesh = false;
	}

	MeshObjects* new_mo = new MeshObjects;

	D3D11_BUFFER_DESC vertexBufferDesc, indexBufferDesc;
	D3D11_SUBRESOURCE_DATA vertexData, indexData;
	HRESULT result;

	// Set the number of vertices in the vertex array.
	new_mo->vertexCount = vertices.size();

	// Set the number of indices in the index array.
	new_mo->indexCount = indices.size();

	// Set up the description of the static vertex buffer.
	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * new_mo->vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertexBufferDesc.CPUAccessFlags = 0;
	vertexBufferDesc.MiscFlags = 0;
	vertexBufferDesc.StructureByteStride = 0;

	// Give the subresource structure a pointer to the vertex data.
	vertexData.pSysMem = vertices.data();
	vertexData.SysMemPitch = 0;
	vertexData.SysMemSlicePitch = 0;

	// Now create the vertex buffer.
	result = device->CreateBuffer(&vertexBufferDesc, &vertexData, &new_mo->vertexBuffer);
	if (FAILED(result))
	{
		retval = false;
	}

	// Set up the description of the static index buffer.
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * new_mo->indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.CPUAccessFlags = 0;
	indexBufferDesc.MiscFlags = 0;
	indexBufferDesc.StructureByteStride = 0;

	// Give the subresource structure a pointer to the index data.
	indexData.pSysMem = indices.data();
	indexData.SysMemPitch = 0;
	indexData.SysMemSlicePitch = 0;

	// Create the index buffer.
	result = device->CreateBuffer(&indexBufferDesc, &indexData, &new_mo->indexBuffer);
	if (FAILED(result))
	{
		retval = false;
	}

	MeshObjects* oldmo = mo;


	buffer_mutex.lock();
	mo = new_mo;
	buffer_mutex.unlock();

	if (oldmo != nullptr)
	{
		oldmo->Release();
		delete oldmo;
	}

	return retval;
}

/*
template<typename VertexType>
inline bool Mesh<VertexType>::Update(ID3D11Device * device, std::vector<VertexType> vertices, std::vector<unsigned long> indices)
{
	vertex_vector = std::vector<VertexType>(vertices);
	index_vector = std::vector<unsigned long>(indices);
	if (vertex_vector.size() > 0 && index_vector.size() > 0)
	{
		return this->Update(device);
	}
	else
	{
		return true;
	}
}
*/

/*
template<typename VertexType>
inline bool Mesh<VertexType>::AddUpdate(ID3D11Device * device, std::vector<VertexType> vertices, std::vector<unsigned long> indices)
{
	
	for (auto it = vertices.begin(); it != vertices.end(); it++)
	{
		this->vertex_vector.push_back(*it);
	}

	for (auto it = indices.begin(); it != indices.end(); it++)
	{
		this->index_vector.push_back(*it);
	}

	if (vertex_vector.size() > 0 && index_vector.size() > 0)
	{
		return this->Update(device);
	}
}
*/

template<typename VertexType>
inline bool Mesh<VertexType>::Update(ID3D11Device * device, VertexType* vertices, int vertex_count, unsigned long* indices, int index_count)
{
	std::vector<VertexType> vertex_vector;
	for (int n = 0; n < vertex_count; n++)
	{
		vertex_vector.push_back(vertices[n]);
	}

	//vertex_vector.assign(vertices, vertices+vertex_count); //Can't do this. Memory will be deleted below.
	std::vector<unsigned long> index_vector;
	for (int n = 0; n < index_count; n++)
	{
		index_vector.push_back(indices[n]);
	}
	//index_vector.assign(indices, indices+index_count); //Can't do this. Memory will be deleted below.

	bool retval = Update(device,vertex_vector,index_vector);

	// ReleaseResources the passed in arrays now that the vertex and index buffers have been created and loaded.
	delete[] vertices;
	delete[] indices;

	return retval;
}

template<typename VertexType>
inline void Mesh<VertexType>::Clear()
{
	//vertex_vector.clear();
	//index_vector.clear();
	if (mo != nullptr) { 
		buffer_mutex.lock();
		mo->Release(); 
		buffer_mutex.unlock();
	}
}

template<typename VertexType>
inline void Mesh<VertexType>::Render(ID3D11DeviceContext * deviceContext, int indexed_count)
{
	if (!rendering_on || empty_mesh) { 
		if (!rendering_on) { TRM::Output::debug("Mesh rendering disabled."); }
		if (empty_mesh) { TRM::Output::debug("Attempted render of empty mesh."); }
		return; 
	}
	unsigned int stride;
	unsigned int offset;

	buffer_mutex.lock();

	if (!mo || mo->vertexCount <= 0 || mo->indexCount <= 0)
	{
		TRM::Output::debug("Mesh changed before buffer lock. Not valid.");
		buffer_mutex.unlock();
		return;
	}

	try
	{

		// Set vertex buffer stride and offset.
		stride = sizeof(VertexType);
		offset = 0;

		deviceContext->RSSetState(rsstate);

		// Set the vertex buffer to active in the input assembler so it can be rendered.
		deviceContext->IASetVertexBuffers(0, 1, &(mo->vertexBuffer), &stride, &offset);

		// Set the index buffer to active in the input assembler so it can be rendered.
		deviceContext->IASetIndexBuffer(mo->indexBuffer, DXGI_FORMAT_R32_UINT, 0);

		// Set the type of primitive that should be rendered from this vertex buffer
		deviceContext->IASetPrimitiveTopology(top);

		//TRM::Output::debug("RegularGrid buffers initialized");
		//deviceContext->DrawIndexed(mo->indexCount, 0, 0);
		deviceContext->DrawIndexedInstanced(mo->indexCount, indexed_count, 0, 0, 0);
	}
	catch (int e)
	{
		TRM::Output::debug("Exception on mesh rendering = " + TRM::Strings::tostring(e));
	}

	//TRM::Output::debug("Mesh render function completed.");
	buffer_mutex.unlock();
	return;
}
