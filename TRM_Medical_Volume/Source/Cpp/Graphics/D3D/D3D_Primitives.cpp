#include "D3D_Primitives.h"

//bool D3D_Primitives::Circle::statics_initialized = false;
//std::mutex D3D_Primitives::Circle::static_initialization_mutex;
//ShaderSet D3D_Primitives::Circle::primline_shader;
//Mesh<ShaderCommons::InputLayouts::Pos2::Vertex> D3D_Primitives::Circle::mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_MODE::D3D11_CULL_BACK);

D3D_Primitives::Circle::Circle(ID3D11Device* dev):
	mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_MODE::D3D11_CULL_BACK)
{
	if (!statics_initialized)
	{
		static_initialization_mutex.lock();
		
		if (!statics_initialized)
		{
			

			statics_initialized = true;
		}

		static_initialization_mutex.unlock();
	}

	InitializeMesh(dev);
	InitializeShaders(dev);

	InitializeColorBuffer(dev);
}

D3D_Primitives::Circle::~Circle()
{
	if (color_buf)
	{
		color_buf->Release();
	}

}

void D3D_Primitives::Circle::SetPosition(XMFLOAT2 pos, XMMATRIX* underlying_transform)
{
	this->position = pos;
	CalculateTransform(underlying_transform);
}

void D3D_Primitives::Circle::SetRadius(float rad, XMMATRIX* underlying_transform)
{
	this->radius = rad;
	CalculateTransform(underlying_transform);
}

void D3D_Primitives::Circle::SetColor(XMFLOAT4 color, ID3D11Device* dev)
{
	color_buf_data.color = color;
	InitializeColorBuffer(dev);
}

void D3D_Primitives::Circle::SetUnderlyingTransform(XMMATRIX * underlying_transform)
{
	CalculateTransform(underlying_transform);
}

XMFLOAT2 D3D_Primitives::Circle::GetPosition()
{
	return position;
}

float D3D_Primitives::Circle::GetRadius()
{
	return radius;
}

void D3D_Primitives::Circle::UpdateMatrixBuffers(ID3D11Device * dev)
{
	transform.UpdateMatrixBuffers(dev);
}

void D3D_Primitives::Circle::Render(ID3D11DeviceContext * con)
{
	primline_shader.PushToContext(con);
	con->VSSetConstantBuffers(0, 1, transform.GetMatricesForBuffer());
	con->PSSetConstantBuffers(0, 1, &color_buf);
	mesh.Render(con, 1);
}

void D3D_Primitives::Circle::CalculateTransform(XMMATRIX * underlying_transform)
{
	XMFLOAT2 scale = XMFLOAT2(radius,radius);
	transform.CalculateMatrices_Transform_Scale_Translate(underlying_transform, scale, position);
}

void D3D_Primitives::Circle::InitializeMesh(ID3D11Device* dev)
{
	mesh.Clear();

	std::vector<ShaderCommons::InputLayouts::Pos2::Vertex> vertices;
	std::vector<unsigned long> indices;

	ShaderCommons::InputLayouts::Pos2::Vertex vert;

	const int lines = 100;
	const float increment = (XM_PI*2.0f) / (float)lines;
	for (int n = 0; n < lines; n++)
	{
		vert.position.x = sin(increment*n);
		vert.position.y = cos(increment*n);
		vertices.push_back(vert);
	}
	for (int n = 1; n < lines; n++)
	{
		indices.push_back(n - 1);
		indices.push_back(n);
	}
	indices.push_back(lines - 1);
	indices.push_back(0);

	/*
	vert.position.x = -1;
	vert.position.y = -1;
	vertices.push_back(vert);
	vert.position.x = 1;
	vert.position.y = 1;
	vertices.push_back(vert);
	vert.position.x = -1;
	vert.position.y = 1;
	vertices.push_back(vert);
	vert.position.x = 1;
	vert.position.y = -1;
	vertices.push_back(vert);
	indices.push_back(lines);
	indices.push_back(lines+1);
	indices.push_back(lines+2);
	indices.push_back(lines+3);
	*/

	mesh.Update(dev, vertices, indices);
}

void D3D_Primitives::Circle::InitializeShaders(ID3D11Device* dev)
{
	std::wstring dir = TRM::FileSystem::Exe_Dir();
	std::wstring ps_filename = dir + L"LinePrimitive_PS.cso";
	std::wstring vs_filename = dir + L"LinePrimitive_VS.cso";

	if(!primline_shader.Initialize(
		dev,
		ShaderCommons::InputLayouts::Pos2::input_layout_description(),
		ps_filename,
		vs_filename))
	{
		TRM::Output::debug("Couldn't create line primtive shader set.");
	}
	else
	{
		TRM::Output::debug("Shader creation successful.");
	}
}

void D3D_Primitives::Circle::InitializeColorBuffer(ID3D11Device * dev)
{
	ID3D11Buffer* old_buffer=color_buf;

	D3D11_BUFFER_DESC desc;
	ZeroMemory(&desc, sizeof(desc));
	desc.ByteWidth = sizeof(color_buf_data);
	desc.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
	desc.MiscFlags = 0;
	desc.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA data;
	data.pSysMem = (const void*)(&color_buf_data);
	data.SysMemPitch = 0;
	data.SysMemSlicePitch = 0;

	ID3D11Buffer** buffer_matrices_pp = &(color_buf);

	//TRM::Output::console("Creating buffers.");

	HRESULT result;

	result = dev->CreateBuffer(
		&desc,
		&data,
		buffer_matrices_pp
	);

	if (old_buffer)
	{
		old_buffer->Release();
	}

	if (FAILED(result))
	{
		TRM::Output::debug("Color buffer creation failed.");
	}
}

ID3D11Buffer ** D3D_Primitives::Circle::GetColorBuffer()
{
	return &color_buf;
}
