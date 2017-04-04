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
	if (m_vertexShader != nullptr) { delete m_vertexShader; }
	if (m_geometryShader != nullptr) { delete m_geometryShader; }
	if (m_pixelShader != nullptr) { delete m_pixelShader; }
	if (m_layout != nullptr) { delete m_layout; }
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
