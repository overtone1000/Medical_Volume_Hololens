#include "pch.h"
#include "ImageStream.h"

ImageStream::ImageStream():
	mesh_image(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK)
{
}

ImageStream::~ImageStream()
{
	ReleaseResources();
}

void ImageStream::InitializeAsynchronously(ID3D11Device * device, ID3D11DeviceContext * deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator ^ locator)
{
	if (initialization_thread.joinable())
	{
		initialization_thread.join();
	}
	else
	{
		initialization_thread.detach();
	}
	
	initialization_thread = std::thread(&ImageStream::Initialize,this,device,deviceContext, devicesupportsVPRT,locator); //This is how a non-static member function of an instance must be called
}

void ImageStream::Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator)
{
	initialized = false;
	context_initialized = false;

	TRM_utils::debug("Initializing Image Stream");

	sampler = CreateSamplerState(device);

	TRM_utils::debug("Initializing shaders");
	InitializeShaders(device, devicesupportsVPRT);

	// Create a constant buffer to store view and projection matrices for the camera.
	const CD3D11_BUFFER_DESC constantBufferDesc_projection(sizeof(viewProjectionConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&constantBufferDesc_projection,
			nullptr,
			&m_viewProjectionConstantBuffer
		)
	);
	
	CreateStaticBuffers(device);

	//Create the blend state for depth buffering
	D3D11_BLEND_DESC BlendState;
	ZeroMemory(&BlendState, sizeof(D3D11_BLEND_DESC));
	for (int n = 0; n < 8; n++)
	{
		BlendState.RenderTarget[n].BlendEnable = TRUE;
		BlendState.RenderTarget[n].BlendOp = D3D11_BLEND_OP_ADD;
		BlendState.RenderTarget[n].BlendOpAlpha = D3D11_BLEND_OP_MAX;
		BlendState.RenderTarget[n].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		BlendState.RenderTarget[n].SrcBlend = D3D11_BLEND_SRC_ALPHA;
		BlendState.RenderTarget[n].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		BlendState.RenderTarget[n].SrcBlendAlpha = D3D11_BLEND_ONE;
		BlendState.RenderTarget[n].DestBlendAlpha = D3D11_BLEND_ONE;
	}
	DX::ThrowIfFailed(device->CreateBlendState(&BlendState, &g_pBlendState));

	m_referenceFrame = locator->CreateStationaryFrameOfReferenceAtCurrentLocation(); //For reference later...

	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.position = XMFLOAT3(0, 0, 2);
	initialstate.transform.orientation.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.orientation.up = XMFLOAT3(0, 1, 0);
	initialstate.transform.camera.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.camera.up = XMFLOAT3(0, 1, 0);

	TRM_utils::debug("Image Stream initialization complete.");

	initialized = true;
}

void ImageStream::Render(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	// Loading is asynchronous. Resources must be created before drawing can occur.
	if (!initialized)
	{
		return;
		TRM_utils::debug("ImageStream initialization isn't complete.");
	}

	if (!UpdateBuffers(deviceContext, cameraPose))
	{
		return;
	}

	if (!context_initialized)
	{
		float bf[4] = { 0, 0, 0, 0 };
		UINT sampleMask = 0xffffffff;
		deviceContext->OMSetBlendState(g_pBlendState, bf, sampleMask);
		context_initialized = true;
	}

	//Load window buffers
	t_shader_hl.PushToContext(deviceContext);
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, &m_d3dViewport);

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, &(ModelWorldTransformBuffer()));
	deviceContext->VSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);

	deviceContext->PSSetConstantBuffers(0, 1, &m_modelworldtransformbuffer);
	deviceContext->PSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);
	
	deviceContext->PSSetShaderResources(0, 1, srv);
	deviceContext->PSSetSamplers(0, 1, &sampler);

	mesh_image.Render(deviceContext, 2);
}

void ImageStream::CreateStaticBuffers(ID3D11Device * device)
{
	if (m_modeltexturetransformbuffer != nullptr)
	{
		m_modeltexturetransformbuffer->Release();
		m_modeltexturetransformbuffer = nullptr;
	}
	//Create model transformbuffer
	CD3D11_BUFFER_DESC constantBufferDesc_transformbuffer;
	constantBufferDesc_transformbuffer.ByteWidth = sizeof(TransformData);
	constantBufferDesc_transformbuffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constantBufferDesc_transformbuffer.Usage = D3D11_USAGE_IMMUTABLE;
	constantBufferDesc_transformbuffer.CPUAccessFlags = 0;// D3D11_CPU_ACCESS_FLAG::D3D11_CPU_ACCESS_WRITE;
	constantBufferDesc_transformbuffer.MiscFlags = 0;
	TransformData td;
	td.textureToModelspace = XMMatrixTranspose(Texturespace_to_Modelspace_Transform);
	td.textureToModelspace_normal = XMMatrixTranspose(Texturespace_to_Modelspace_Transform_Normal);
	td.modelToTexturespace = XMMatrixTranspose(Modelspace_to_Texturespace_Transform);
	td.modelToTexturespace_normal = XMMatrixTranspose(Modelspace_to_Texturespace_Transform_Normal);
	td.model_dimensions[0] = this->GetTexture()->volumedata.width;
	td.model_dimensions[1] = this->GetTexture()->volumedata.height;
	td.model_dimensions[2] = this->GetTexture()->volumedata.depth;
	D3D11_SUBRESOURCE_DATA transformbufferinit;
	transformbufferinit.pSysMem = &td;
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&constantBufferDesc_transformbuffer,
			&transformbufferinit,
			&m_modeltexturetransformbuffer
		)
	);
}
