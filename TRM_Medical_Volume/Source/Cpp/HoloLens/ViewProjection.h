#pragma once

#include "d3d11.h"
#include "ProjectIncludes.h"
#include "..\Graphics\D3D\DXMathHelper.h"


using namespace WindowsHolographicCodeSamples;
using namespace Windows::Graphics::Holographic;
using namespace Windows::Foundation::Numerics;

class ViewProjection
{
public:
	ViewProjection();
	~ViewProjection();
	void Initialize(ID3D11Device* device, Windows::Perception::Spatial::SpatialLocator^ locator); //This needs to be run once in the beginning. Not too long, so didn't multithread it.
	void ReleaseResources();
	void Update(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose); //Run this in the beginning of the render loop.
	ID3D11Buffer** CurrentViewProjectionTransformBuffer();
	//ID3D11Buffer** CurrentProjectionTransformBuffer();
	D3D11_VIEWPORT* Viewport();
	Windows::Perception::Spatial::SpatialStationaryFrameOfReference^ ReferenceFrame();
private:
	bool initialized = false;
	Windows::Perception::Spatial::SpatialStationaryFrameOfReference^ m_referenceFrame_stationary;
	D3D11_VIEWPORT m_d3dViewport;
	ViewProjectionConstantBuffer viewProjectionConstantBufferData; //this needs to be updated every frame
	ID3D11Buffer* m_viewProjectionConstantBuffer;

	struct ProjectionTransformBuffer
	{
		DirectX::XMFLOAT4X4 projectionTransform[2];
	};
	// Assert that the constant buffer remains 16-byte aligned (best practice).
	static_assert((sizeof(ProjectionTransformBuffer) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");
	ProjectionTransformBuffer projectionConstantBufferData;
	ID3D11Buffer* m_projectionConstantBuffer;

};