#include "ShaderSet.h"


ShaderSet::ShaderSet()
{
}

ShaderSet::~ShaderSet()
{
	Shutdown();
}

bool ShaderSet::Initialize(ID3D11Device * device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring pixel_shader_filename, std::wstring vertex_shader_filename)
{
	Shutdown();

	usegeometryshader = false;
	
	bool retval =
		CreateVertexShader(device, layout_description, vertex_shader_filename) &&
		CreatePixelShader(device, pixel_shader_filename);

	return retval;
}

bool ShaderSet::Initialize(ID3D11Device * device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring pixel_shader_filename, std::wstring geometry_shader_filename, std::wstring vertex_shader_filename)
{
	Shutdown();

	usegeometryshader = true;

	bool retval =
		CreateVertexShader(device, layout_description, vertex_shader_filename) &&
		CreatePixelShader(device, pixel_shader_filename) &&
		CreateGeometryShader(device, geometry_shader_filename);

	return retval;
}

bool ShaderSet::Initialize(ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11VertexShader * vertexshader)
{
	Shutdown();

	usegeometryshader = false;
	
	m_vertexShader = vertexshader;
	m_pixelShader = pixelshader;
	m_layout = inputlayout;

	return true;
}

bool ShaderSet::Initialize(ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11GeometryShader * geometryshader, ID3D11VertexShader * vertexshader)
{
	Shutdown();

	if (m_geometryShader == nullptr)
	{
		return Initialize(inputlayout, pixelshader, vertexshader);
	}
	else
	{
		usegeometryshader = true;
		m_vertexShader = vertexshader;
		m_geometryShader = geometryshader;
		m_pixelShader = pixelshader;
		m_layout = inputlayout;
	}
	
	return true;
}

void ShaderSet::Shutdown()
{
	//TRM::Output::debug("Shutting down shaderset");
	if (m_vertexShader != nullptr) 
	{ 
		m_vertexShader->Release();
		//delete m_vertexShader;
		m_vertexShader = nullptr;
	}
	if (m_geometryShader != nullptr)
	{
		m_geometryShader->Release();
		//delete m_geometryShader;
		m_geometryShader = nullptr;
	}
	if (m_pixelShader != nullptr)
	{
		m_pixelShader->Release();
		//delete m_pixelShader;
		m_pixelShader = nullptr;
	}
	if (m_layout != nullptr)
	{
		m_layout->Release();
		//delete m_layout;
		m_layout = nullptr;
	}
}

void ShaderSet::PushToContext(ID3D11DeviceContext * deviceContext)
{
	// Set the vertex input layout.
	
	deviceContext->IASetInputLayout(m_layout);

	// Set the vertex and pixel shaders that will be used to render this triangle.
	deviceContext->VSSetShader(m_vertexShader, NULL, 0);
	if (usegeometryshader) { deviceContext->GSSetShader(m_geometryShader, NULL, 0); }
	deviceContext->PSSetShader(m_pixelShader, NULL, 0);
}

bool ShaderSet::CreateVertexShader(ID3D11Device * device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring vertex_shader_filename)
{
	if (!TRM::FileSystem::fileexists(vertex_shader_filename.c_str()))
	{
		return false;
	}

	std::vector<char> vs_data = TRM::FileSystem::file_to_array(vertex_shader_filename);

	HRESULT res;
	res = device->CreateVertexShader((void*)(vs_data.data()), vs_data.size(), nullptr, &m_vertexShader);
	if (FAILED(res))
	{
		TRM::Output::debug("Vertex shader creation failed.");
		return false;
	}
	res = device->CreateInputLayout((const D3D11_INPUT_ELEMENT_DESC*)(layout_description.data()), layout_description.size(), (void*)(vs_data.data()), vs_data.size(), &m_layout);
	if (FAILED(res))
	{
		TRM::Output::debug("Input layout creation failed.");
		return false;
	}

	return true;
}

bool ShaderSet::CreatePixelShader(ID3D11Device * device, std::wstring pixel_shader_filename)
{
	if (!TRM::FileSystem::fileexists(pixel_shader_filename.c_str()))
	{
		return false;
	}

	std::vector<char> ps_data = TRM::FileSystem::file_to_array(pixel_shader_filename);

	HRESULT res;
	res = device->CreatePixelShader((void*)(ps_data.data()), ps_data.size(), nullptr, &m_pixelShader);
	if (FAILED(res))
	{
		TRM::Output::debug("Pixel shader creation failed.");
		return false;
	}

	return true;
}

bool ShaderSet::CreateGeometryShader(ID3D11Device * device, std::wstring geometry_shader_filename)
{
	if (!TRM::FileSystem::fileexists(geometry_shader_filename.c_str()))
	{
		return false;
	}

	std::vector<char> gs_data = TRM::FileSystem::file_to_array(geometry_shader_filename);

	HRESULT res;
	res = device->CreateGeometryShader((void*)(gs_data.data()), gs_data.size(), nullptr, &m_geometryShader);
	if (FAILED(res))
	{
		TRM::Output::debug("Geometry shader creation failed.");
		return false;
	}

	return true;
}
