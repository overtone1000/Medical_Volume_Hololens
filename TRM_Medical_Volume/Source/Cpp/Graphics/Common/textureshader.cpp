#include "pch.h"
#include "textureshader.h"
#include "..\Common\TRM_utils.h"


textureshader::textureshader()
{
}

textureshader::~textureshader()
{
}

bool textureshader::Initialize(ID3D11Device* device, HWND hwnd, ID3D11SamplerState* samplerstate)
{
	bool result;

	WCHAR* vertexshader = L"C:\\Users\\Tyler Moore\\Dropbox\\My Programs\\Visual Studio\\TRM_Medical_Volume\\shaders\\Texture_vs.hlsl";
	WCHAR* pixelshader = L"C:\\Users\\Tyler Moore\\Dropbox\\My Programs\\Visual Studio\\TRM_Medical_Volume\\shaders\\Texture_ps_monochromatic.hlsl";

	m_sampleState = samplerstate;

	// Initialize the vertex and pixel shaders.
	result = InitializeShader(device, hwnd, vertexshader, pixelshader);
	
	if (!result)
	{
		return false;
	}

	TRM_utils::debug("Shaders initialized");

	return true;
}

void textureshader::Shutdown()
{
	// Shutdown the vertex and pixel shaders as well as the related objects.
	ShutdownShader();

	return;
}

bool textureshader::PushToContext(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix,
	const XMMATRIX& projectionMatrix, ID3D11ShaderResourceView* texture)
{
	bool result;


	// Set the shader parameters that it will use for rendering.
	result = PushBuffersToContext(deviceContext, worldMatrix, viewMatrix, projectionMatrix, texture);
	if (!result)
	{
		return false;
	}

	// Now render the prepared buffers with the shader.
	PushShadersToContext(deviceContext);

	return true;
}

bool textureshader::InitializeShader(ID3D11Device* device, HWND hwnd, WCHAR* vsFilename, WCHAR* psFilename)
{
	TRM_utils::debug("Initializing shaders.");
	HRESULT result;
	ID3D10Blob* errorMessage;
	ID3D10Blob* vertexShaderBuffer;
	ID3D10Blob* pixelShaderBuffer;
	
	unsigned int numElements;
	D3D11_BUFFER_DESC matrixBufferDesc;

	// Initialize the pointers this function will use to null.
	errorMessage = 0;
	vertexShaderBuffer = 0;
	pixelShaderBuffer = 0;

	// Compile the vertex shader code.
	result = D3DCompileFromFile(vsFilename, NULL, NULL, "main", "vs_4_0", D3D10_SHADER_ENABLE_STRICTNESS, 0,
	&vertexShaderBuffer, &errorMessage);
	if (FAILED(result))
	{
		// If the shader failed to compile it should have writen something to the error message.
		if (errorMessage)
		{
			TRM_utils::debug("Check error file.");
			OutputShaderErrorMessage(errorMessage, hwnd, vsFilename);
		}
		// If there was nothing in the error message then it simply could not find the shader file itself.
		else
		{
			//MessageBox(hwnd, vsFilename, L"Missing Shader File", MB_OK);
			TRM_utils::debug("Missing shader file.");
		}

		return false;
	}

	// Compile the pixel shader code.
	result = D3DCompileFromFile(psFilename, NULL, NULL, "main", "ps_4_0", D3D10_SHADER_ENABLE_STRICTNESS, 0,
		&pixelShaderBuffer, &errorMessage);
	if (FAILED(result))
	{
		// If the shader failed to compile it should have writen something to the error message.
		if (errorMessage)
		{
			TRM_utils::debug("Check error file.");
			OutputShaderErrorMessage(errorMessage, hwnd, psFilename);
		}
		// If there was nothing in the error message then it simply could not find the file itself.
		else
		{
			//MessageBox(hwnd, psFilename, L"Missing Shader File", MB_OK);
			TRM_utils::debug("Missing shader file.");
		}

		return false;
	}

	// Create the vertex shader from the buffer.
	result = device->CreateVertexShader(vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), NULL, &m_vertexShader);
	if (FAILED(result))
	{
		TRM_utils::debug("VS failed creation.");
		return false;
	}

	// Create the pixel shader from the buffer.
	result = device->CreatePixelShader(pixelShaderBuffer->GetBufferPointer(), pixelShaderBuffer->GetBufferSize(), NULL, &m_pixelShader);
	if (FAILED(result))
	{
		TRM_utils::debug("PS failed creation.");
		return false;
	}
	

	// Get a count of the elements in the layout.
	D3D11_INPUT_ELEMENT_DESC polygonLayout[2];
	polygonLayout[0] = Medical_Texture3D::vertex_input_description();
	polygonLayout[1] = Medical_Texture3D::texture_input_description();
	numElements = sizeof(polygonLayout) / sizeof(polygonLayout[0]);
	numElements = 2;

	// Create the vertex input layout.
	result = device->CreateInputLayout(polygonLayout, numElements, vertexShaderBuffer->GetBufferPointer(),
		vertexShaderBuffer->GetBufferSize(), &m_layout);
	if (FAILED(result))
	{
		TRM_utils::debug("Inputlayout failed creation.");
		return false;
	}

	// ReleaseResources the vertex shader buffer and pixel shader buffer since they are no longer needed.
	vertexShaderBuffer->Release();
	vertexShaderBuffer = 0;

	pixelShaderBuffer->Release();
	pixelShaderBuffer = 0;

	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader.
	matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
	matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrixBufferDesc.MiscFlags = 0;
	matrixBufferDesc.StructureByteStride = 0;

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	result = device->CreateBuffer(&matrixBufferDesc, NULL, &m_matrixBuffer);
	if (FAILED(result))
	{
		TRM_utils::debug("Constant buffer failed creation.");
		return false;
	}

	return true;
}

void textureshader::ShutdownShader()
{
	
	// ReleaseResources the sampler state.
	if (m_sampleState)
	{
		m_sampleState->Release();
		m_sampleState = 0;
	}

	// ReleaseResources the matrix constant buffer.
	if (m_matrixBuffer)
	{
		m_matrixBuffer->Release();
		m_matrixBuffer = 0;
	}

	// ReleaseResources the layout.
	if (m_layout)
	{
		m_layout->Release();
		m_layout = 0;
	}

	// ReleaseResources the pixel shader.
	if (m_pixelShader)
	{
		m_pixelShader->Release();
		m_pixelShader = 0;
	}

	// ReleaseResources the vertex shader.
	if (m_vertexShader)
	{
		m_vertexShader->Release();
		m_vertexShader = 0;
	}

	return;
}

bool textureshader::PushBuffersToContext(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix_p, const XMMATRIX& viewMatrix_p,
	const XMMATRIX& projectionMatrix_p, ID3D11ShaderResourceView* texture)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	MatrixBufferType* dataPtr;
	unsigned int bufferNumber;


	// Transpose the matrices to prepare them for the shader.
	XMMATRIX worldMatrix = XMMatrixTranspose(worldMatrix_p);
	XMMATRIX viewMatrix = XMMatrixTranspose(viewMatrix_p);
	XMMATRIX projectionMatrix = XMMatrixTranspose(projectionMatrix_p);

	// Lock the constant buffer so it can be written to.
	result = deviceContext->Map(m_matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result))
	{
		return false;
	}

	// Get a pointer to the data in the constant buffer.
	dataPtr = (MatrixBufferType*)mappedResource.pData;
	
	// Copy the matrices into the constant buffer.
	dataPtr->world = worldMatrix;
	dataPtr->view = viewMatrix;
	dataPtr->projection = projectionMatrix;

	// Unlock the constant buffer.
	deviceContext->Unmap(m_matrixBuffer, 0);

	// Set the position of the constant buffer in the vertex shader.
	bufferNumber = 0;

	// Finanly set the constant buffer in the vertex shader with the updated values.
	deviceContext->VSSetConstantBuffers(bufferNumber, 1, &m_matrixBuffer);

	// Set shader texture resource in the pixel shader.
	deviceContext->PSSetShaderResources(0, 1, &texture);

	return true;
}

void textureshader::PushShadersToContext(ID3D11DeviceContext* deviceContext)
{
	// Set the vertex input layout.
	deviceContext->IASetInputLayout(m_layout);

	// Set the vertex and pixel shaders that will be used to render this triangle.
	deviceContext->VSSetShader(m_vertexShader, NULL, 0);
	deviceContext->PSSetShader(m_pixelShader, NULL, 0);

	// Set the sampler state in the pixel shader.
	deviceContext->PSSetSamplers(0, 1, &m_sampleState);

	return;
}

