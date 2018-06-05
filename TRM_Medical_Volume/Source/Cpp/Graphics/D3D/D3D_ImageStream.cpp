#include "D3D_ImageStream.h"

D3D_ImageStream::D3D_ImageStream()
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

	std::string vertexShaderFileName_texture = "PixelShader.cso";
	std::string pixelShaderFileName_texture = "VertexShader.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC texture_input_description;
	texture_input_description.SemanticName = "TEXCOORD";
	texture_input_description.SemanticIndex = 0;
	texture_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	texture_input_description.InputSlot = 0;
	texture_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	texture_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	texture_input_description.InstanceDataStepRate = 0;

	static const D3D11_INPUT_ELEMENT_DESC textureinputelements[] =
	{
		vertex_input_description,
		texture_input_description
	};

	device->CreateVertexShader(&fileData[0], fileData.size(), nullptr, &m_vertexShader);

	device->CreateInputLayout(input_element_descs, input_element_count, &fileData[0], fileData.size(), &m_layout);
	device->CreatePixelShader(&fileData[0], fileData.size(), nullptr, &m_pixelShader);

	color_shader.Initialize(GetDevice(),hwnd,,);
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
