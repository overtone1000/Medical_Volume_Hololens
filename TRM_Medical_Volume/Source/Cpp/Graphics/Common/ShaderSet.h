#pragma once
#include <d3d11.h>
#include "..\..\Common\TRM_utils.h"
class ShaderSet
{
public:
	ShaderSet();
	~ShaderSet();
	bool Initialize(ID3D11Device*, HWND, ID3D11InputLayout*, ID3D11PixelShader*, ID3D11GeometryShader*, ID3D11VertexShader*);
	void Shutdown();
	void PushToContext(ID3D11DeviceContext*);

protected:
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11GeometryShader* m_geometryShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	bool usegeometryshader = false;
};

