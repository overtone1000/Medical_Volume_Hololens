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

	std::string ps_filename = "PixelShader.cso";
	std::string vs_filename = "VertexShader.cso";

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

	static const D3D11_INPUT_ELEMENT_DESC colorinputelements[] =
	{
		vertex_input_description,
		color_input_description
	};

	ID3D11VertexShader* vs;
	ID3D11PixelShader* ps;
	ID3D11InputLayout* il;

	if (!(TRM::FileSystem::fileexists(ps_filename.c_str()) && TRM::FileSystem::fileexists(vs_filename.c_str())))
	{
		TCHAR NPath[MAX_PATH];
		GetCurrentDirectory(MAX_PATH, NPath);

		TRM::Output::console(TRM::Strings::tostring(NPath));
		return false;
	}

	std::vector<char> vs_data = TRM::FileSystem::file_to_array(vs_filename);
	std::vector<char> ps_data = TRM::FileSystem::file_to_array(ps_filename);


	components.m_device->CreateVertexShader((void*)(vs_data[0]), vs_data.size(), nullptr, &vs);
	components.m_device->CreateInputLayout(colorinputelements, ARRAYSIZE(colorinputelements), (void*)(vs_data[0]), vs_data.size(), &il);

	components.m_device->CreatePixelShader((void*)(ps_data[0]), ps_data.size(), nullptr, &ps);

	return color_shader.Initialize(GetDevice(),il,ps,vs);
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
