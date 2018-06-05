#pragma once
#include <d3d11.h>
#include "..\..\Common\TRM.h"
class ShaderSet
{
public:
	ShaderSet();
	~ShaderSet();
	bool Initialize(ID3D11Device * device, ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11VertexShader * vertexshader);
	bool Initialize(ID3D11Device * device, ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11GeometryShader * geometryshader, ID3D11VertexShader * vertexshader);
	void Shutdown();
	void PushToContext(ID3D11DeviceContext*);

protected:
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11GeometryShader* m_geometryShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	bool usegeometryshader = false;
};

