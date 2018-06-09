#include "HLC_ImageStream.h"

HLC_ImageStream::HLC_ImageStream():
	line_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_LINELIST,D3D11_CULL_MODE::D3D11_CULL_BACK),
	tri_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_NONE)
{
	
}

HLC_ImageStream::~HLC_ImageStream()
{
	ReleaseResources();
}

void HLC_ImageStream::ReleaseResources()
{

}

bool HLC_ImageStream::Initialize(ID3D11Device* device)
{

	std::wstring dir = TRM::FileSystem::Exe_Dir();
	std::wstring ps_filename = dir+L"PixelShader.cso";
	std::wstring vs_filename = dir+L"VertexShader.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC color_input_description;
	color_input_description.SemanticName = "COLOR";
	color_input_description.SemanticIndex = 0;
	color_input_description.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	color_input_description.InputSlot = 0;
	color_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	color_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	color_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> colorinputelements =
	{
		vertex_input_description,
		color_input_description
	};

	if (!color_shader.Initialize(device, colorinputelements, ps_filename, vs_filename))
	{
		return false;
	}

	line_mesh.Clear();

	std::vector<VertexType_col> vertices;
	std::vector<unsigned long> indices;

	VertexType_col vert;

	vert.color = XMFLOAT4(1, 0, 0, 1);

	vert.position = XMFLOAT3(-0.5,-0.5, 0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(0.5, -0.5, 0);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(0.5, 0.5, 0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(-0.5, 0.5, 0);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(5, 15, 0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(5, 20, 0);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(10, 20, 0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT3(5, 20, 0);
	vertices.push_back(vert);

	indices.push_back(0);
	indices.push_back(1);
	indices.push_back(1);
	indices.push_back(2);
	indices.push_back(2);
	indices.push_back(3);
	indices.push_back(3);
	indices.push_back(0);

	indices.push_back(0);
	indices.push_back(2);
	indices.push_back(1);
	indices.push_back(3);

	indices.push_back(4);
	indices.push_back(5);
	indices.push_back(5);
	indices.push_back(6);
	indices.push_back(6);
	indices.push_back(7);
	indices.push_back(7);
	indices.push_back(4);

	line_mesh.Update(device, vertices, indices);
	tri_mesh.Update(device, vertices, indices);

	return true;
}

void HLC_ImageStream::Update(ID3D11Device* device)
{
	
}

void HLC_ImageStream::Render(ID3D11DeviceContext* context, ID3D11Buffer* projection_matrices)
{
	color_shader.PushToContext(context);

	context->VSSetConstantBuffers(0, 1, &projection_matrices);
	context->PSSetConstantBuffers(0, 1, &projection_matrices);

	line_mesh.Render(context, 1);
	tri_mesh.Render(context,1);
}
