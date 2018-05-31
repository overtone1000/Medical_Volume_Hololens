#pragma once

#ifndef D3D10_SHADER_ENABLE_STRICTNESS
#define D3D10_SHADER_ENABLE_STRICTNESS (1 << 11)
#endif // !D3D10_SHADER_ENABLE_STRICTNESS

#include <d3d11.h>
#include <d3d10shader.h>
#include <d3dcompiler.h>
#include <directxmath.h>
#include <fstream>
#include "..\..\Medical_Volume\Medical_Texture3D.h"
#include "shaderbase.h"
#include "..\..\Common\TRM_utils.h"
using namespace DirectX;
//using namespace std;


class textureshader : public shaderbase {
public:
	textureshader();
	~textureshader();

	bool Initialize(ID3D11Device*, HWND, ID3D11SamplerState*);
	void Shutdown();
	bool PushToContext(ID3D11DeviceContext*, const XMMATRIX&, const XMMATRIX&, const XMMATRIX&, ID3D11ShaderResourceView*);
	bool PushBuffersToContext(ID3D11DeviceContext*, const XMMATRIX&, const XMMATRIX&, const XMMATRIX&, ID3D11ShaderResourceView*);
	void PushShadersToContext(ID3D11DeviceContext*);

private:
	bool InitializeShader(ID3D11Device*, HWND, WCHAR*, WCHAR*);
	void ShutdownShader();

private:
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	ID3D11Buffer* m_matrixBuffer = nullptr;
	ID3D11SamplerState* m_sampleState = nullptr;
};