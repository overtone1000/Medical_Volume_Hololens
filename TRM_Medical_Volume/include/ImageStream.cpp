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

	InitializeSpatialModel(device);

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
	deviceContext->VSSetConstantBuffers(0, 1, ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);

	deviceContext->PSSetConstantBuffers(0, 1, ModelWorldTransformBuffer());
	deviceContext->PSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);
	
	deviceContext->PSSetShaderResources(0, 1, srv);
	deviceContext->PSSetSamplers(0, 1, &sampler);

	mesh_image.Render(deviceContext, 2);
}

void ImageStream::Update(ID3D11Device * device, HolographicFrame ^ holographicFrame, SpatialInteractionSourceState ^ pointerState)
{
	UpdateModelTransform(holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
}

void ImageStream::InitializeSpatialModel(ID3D11Device * device)
{
	RegularGridSpatialParameters sp;
	sp.modelspace_is_righthanded = true;
	sp.texturespace_is_righthanded = true;
	sp.model_directions[0] = XMFLOAT3(1, 0, 0);
	sp.model_directions[1] = XMFLOAT3(0, 1, 0);
	sp.model_directions[2] = XMFLOAT3(0, 0, 1);
	sp.model_origin = XMFLOAT3(0.5, 0.5, 0);
	sp.model_voxelcounts[0] = 1;
	sp.model_voxelcounts[1] = 1;
	sp.model_voxelcounts[2] = 1;
	sp.model_voxeldimensions = XMFLOAT3(1, 1, 0);
	sp.scale_ratio = 1.0;
	RegularGrid_SpatialModel::InitializeSpatialModel(device, sp);
}

bool ImageStream::UpdateBuffers(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	if (!UpdateSpatialBuffer(deviceContext))
	{
		return false;
	}

	return true;
}

void ImageStream::ReleaseResources()
{
	RegularGrid_SpatialModel::ReleaseResources();
}
