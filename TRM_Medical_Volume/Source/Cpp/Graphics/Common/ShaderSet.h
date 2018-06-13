#pragma once
#include <d3d11_1.h>
#include "..\..\Common\TRM.h"
class ShaderSet
{
public:
	ShaderSet();
	~ShaderSet();
	bool Initialize(ID3D11Device* device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring pixel_shader_filename, std::wstring vertex_shader_filename);
	bool Initialize(ID3D11Device* device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring pixel_shader_filename, std::wstring geometry_shader_filename, std::wstring vertex_shader_filename);
	bool Initialize(ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11VertexShader * vertexshader);
	bool Initialize(ID3D11InputLayout * inputlayout, ID3D11PixelShader * pixelshader, ID3D11GeometryShader * geometryshader, ID3D11VertexShader * vertexshader);
	void Shutdown();
	void PushToContext(ID3D11DeviceContext*);

protected:
	bool CreateVertexShader(ID3D11Device * device, std::vector<D3D11_INPUT_ELEMENT_DESC> layout_description, std::wstring vertex_shader_filename);
	bool CreatePixelShader(ID3D11Device * device, std::wstring pixel_shader_filename);
	bool CreateGeometryShader(ID3D11Device * device, std::wstring geometry_shader_filename);
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11GeometryShader* m_geometryShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	bool usegeometryshader = false;
};

