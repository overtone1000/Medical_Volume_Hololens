#include "HLC_ImageStream.h"

HLC_ImageStream::HLC_ImageStream():
	line_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_LINELIST,D3D11_CULL_MODE::D3D11_CULL_BACK),
	tri_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_BACK)
{
	
}

HLC_ImageStream::~HLC_ImageStream()
{
	ReleaseResources();
}

void HLC_ImageStream::ReleaseResources()
{
	if (m_viewProjectionConstantBuffer)
	{
		m_viewProjectionConstantBuffer->Release();
		m_viewProjectionConstantBuffer = nullptr;
	}
}

bool HLC_ImageStream::Initialize(ID3D11Device* device)
{

	std::wstring dir = TRM::FileSystem::Exe_Dir();
	std::wstring ps_filename = dir+L"PixelShader.cso";
	std::wstring vs_filename = dir+L"VertexShader.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC color_input_description;
	color_input_description.SemanticName = "COLOR0";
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

	std::vector<VertexType_col_2D> vertices;
	std::vector<unsigned long> indices;

	VertexType_col_2D vert;

	vert.color = XMFLOAT4(0, 0, 0, 1);

	vert.position = XMFLOAT2(-0.5,-0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT2(0.5, -0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT2(0.5, 0.5);
	vertices.push_back(vert);

	vert.position = XMFLOAT2(-0.5, 0.5);
	vertices.push_back(vert);

	indices.push_back(0);
	indices.push_back(1);
	indices.push_back(1);
	indices.push_back(2);
	indices.push_back(2);
	indices.push_back(3);
	indices.push_back(3);
	indices.push_back(0);

	line_mesh.Update(device, vertices, indices);

	return true;
}

void HLC_ImageStream::Update(ID3D11Device* device)
{
	
}

void HLC_ImageStream::Render(ID3D11DeviceContext* context)
{
	color_shader.PushToContext(context);


	float bf[4] = { 0, 0, 0, 0 };
	UINT sampleMask = 0xffffffff;
	context->OMSetBlendState(g_pBlendState, bf, sampleMask);

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, model.ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(0, 1, &srv_NV12_luma);

	line_mesh.Render(context, 0);
}
