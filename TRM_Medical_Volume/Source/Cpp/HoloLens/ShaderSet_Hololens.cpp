#include "pch.h"
#include "ShaderSet_Hololens.h"

ShaderSet_Hololens::ShaderSet_Hololens()
{
	ShaderSet::ShaderSet();
}

ShaderSet_Hololens::~ShaderSet_Hololens()
{
	ShaderSet::~ShaderSet();
}

bool ShaderSet_Hololens::ResourcesInitialized()
{
	return vs_initialized && gs_initialized && ps_initialized && il_initialized;
}

void ShaderSet_Hololens::InitializeAsynchronously(ID3D11Device * device, const D3D11_INPUT_ELEMENT_DESC* input_element_descs, int input_element_count, std::wstring vertexshaderfilename, std::wstring geometryshaderfilename, std::wstring pixelshaderfilename, bool VPRT)
{

	/*
	static const D3D11_INPUT_ELEMENT_DESC vertexDesc[] =
		{
			Medical_Texture3D::vertex_input_description(),
			Medical_Texture3D::texture_input_description()
		};
	ARRAYSIZE(vertexDesc)
	*/

	usegeometryshader = !VPRT;

	Concurrency::task<std::vector<byte>> loadVSTask;
	Concurrency::task<std::vector<byte>> loadGSTask;
	Concurrency::task<std::vector<byte>> loadPSTask;

	// Load shaders asynchronously.'
		loadVSTask = DX::ReadDataAsync(vertexshaderfilename);
		if (usegeometryshader) { loadGSTask = DX::ReadDataAsync(geometryshaderfilename); }
		loadPSTask = DX::ReadDataAsync(pixelshaderfilename);
	
	// After the vertex shader file is loaded, create the shader and input layout.
	Concurrency::task<void> createVSTask = loadVSTask.then([this, vertexshaderfilename, device, input_element_descs, input_element_count](const std::vector<byte>& fileData)
	{
		TRM::Output::debug("Creating vertex shader " +TRM::Strings::utf8_encode(vertexshaderfilename));
		DX::ThrowIfFailed(device->CreateVertexShader(&fileData[0], fileData.size(), nullptr, &m_vertexShader));
		vs_initialized = true;
		
		DX::ThrowIfFailed(device->CreateInputLayout(input_element_descs, input_element_count, &fileData[0], fileData.size(), &m_layout));
		il_initialized = true;
	});

	// After the pixel shader file is loaded, create the shader and constant buffer.
	Concurrency::task<void> createPSTask = loadPSTask.then([this, pixelshaderfilename, device](const std::vector<byte>& fileData)
	{
		TRM::Output::debug("Creating pixel shader " +TRM::Strings::utf8_encode(pixelshaderfilename));
		DX::ThrowIfFailed(device->CreatePixelShader(&fileData[0], fileData.size(), nullptr, &m_pixelShader));
		ps_initialized = true;
	});

	Concurrency::task<void> createGSTask;
	if (usegeometryshader)
	{
		// After the pass-through geometry shader file is loaded, create the shader.
		createGSTask = loadGSTask.then([this,device](const std::vector<byte>& fileData)
		{
			DX::ThrowIfFailed(device->CreateGeometryShader(&fileData[0],fileData.size(),nullptr,&m_geometryShader));
			gs_initialized = true;
		});
	}
	else
	{
		gs_initialized = true;
	}
}
