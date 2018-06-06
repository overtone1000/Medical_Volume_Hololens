#include "D3D_ImageStream.h"

D3D_ImageStream::D3D_ImageStream():
	line_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_LINELIST,D3D11_CULL_MODE::D3D11_CULL_BACK),
	tri_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_BACK)
{
	D3D_Window::D3D_Window();
}

D3D_ImageStream::~D3D_ImageStream()
{
	D3D_Window::~D3D_Window();
}

bool D3D_ImageStream::Initialize(HWND hwnd)
{
	if (!D3D_Window::Initialize(hwnd))
	{
		return false;
	}
	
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
	color_input_description.SemanticName = "COLOR0";
	color_input_description.SemanticIndex = 0;
	color_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	color_input_description.InputSlot = 0;
	color_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	color_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	color_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> colorinputelements =
	{
		vertex_input_description,
		color_input_description
	};

	return color_shader.Initialize(GetDevice(), colorinputelements,ps_filename,vs_filename);
}

void D3D_ImageStream::Update()
{
	if (!Initialized())
	{
		return;
	}
}

void D3D_ImageStream::Render()
{
	if (!Initialized())
	{
		return;
	}

	D3D_Engine::BeginScene(XMFLOAT4(1,0,0,1));

	D3D_Engine::EndScene();
}
