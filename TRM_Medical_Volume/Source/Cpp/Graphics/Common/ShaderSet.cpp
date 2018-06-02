#include "pch.h"
#include "ShaderSet.h"


ShaderSet::ShaderSet()
{
}

ShaderSet::~ShaderSet()
{
	Shutdown();
}

bool ShaderSet::Initialize(ID3D11Device * device, HWND, ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11GeometryShader * geometryshader, ID3D11VertexShader * vertexshader)
{
	m_vertexShader = vertexshader;
	if(m_geometryShader!=nullptr)
	{
		m_geometryShader = geometryshader;
		usegeometryshader = true;
	}
	else
	{
		usegeometryshader = false;
	}	
	m_pixelShader = pixelshader;
	m_layout = inputlayout;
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
