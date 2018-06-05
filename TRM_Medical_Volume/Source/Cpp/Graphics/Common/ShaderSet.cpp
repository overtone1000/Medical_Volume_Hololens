#include "ShaderSet.h"


ShaderSet::ShaderSet()
{
}

ShaderSet::~ShaderSet()
{
	Shutdown();
}

bool ShaderSet::Initialize(ID3D11Device * device, ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11VertexShader * vertexshader)
{
	usegeometryshader = false;
	m_geometryShader = nullptr;
	m_vertexShader = vertexshader;
	m_pixelShader = pixelshader;
	m_layout = inputlayout;

	return true;
}

bool ShaderSet::Initialize(ID3D11Device * device, ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11GeometryShader * geometryshader, ID3D11VertexShader * vertexshader)
{
	if (m_geometryShader == nullptr)
	{
		return Initialize(device, inputlayout, pixelshader, vertexshader);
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
		//m_vertexShader->Release();
		delete m_vertexShader;
		m_vertexShader = nullptr;
	}
	if (m_geometryShader != nullptr)
	{
		//m_geometryShader->Release();
		delete m_geometryShader;
		m_geometryShader = nullptr;
	}
	if (m_pixelShader != nullptr)
	{
		//m_pixelShader->Release();
		delete m_pixelShader;
		m_pixelShader = nullptr;
	}
	if (m_layout != nullptr)
	{
		//m_layout->Release();
		delete m_layout;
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
