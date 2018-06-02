#include "pch.h"
#include "ViewProjection.h"

ViewProjection::ViewProjection()
{
}

ViewProjection::~ViewProjection()
{
	ReleaseResources();
}

void ViewProjection::Initialize(ID3D11Device * device, Windows::Perception::Spatial::SpatialLocator^ locator)
{
	// Create a constant buffer to store view and projection matrices for the camera.
	const CD3D11_BUFFER_DESC constantBufferDesc_viewprojection(sizeof(viewProjectionConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&constantBufferDesc_viewprojection,
			nullptr,
			&m_viewProjectionConstantBuffer
		)
	);

	const CD3D11_BUFFER_DESC constantBufferDesc_projection(sizeof(projectionConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&constantBufferDesc_projection,
			nullptr,
			&m_projectionConstantBuffer
		)
	);

	m_referenceFrame_stationary = locator->CreateStationaryFrameOfReferenceAtCurrentLocation(); //For reference later...
	//m_referenceFrame_attached = locator->CreateAttachedFrameOfReferenceAtCurrentHeading();

	initialized = true;
}

void ViewProjection::ReleaseResources()
{
	if (m_viewProjectionConstantBuffer)
	{
		m_viewProjectionConstantBuffer->Release();
		m_viewProjectionConstantBuffer = nullptr;
	}
	if (m_projectionConstantBuffer)
	{
		m_projectionConstantBuffer->Release();
		m_projectionConstantBuffer = nullptr;
	}
}

void ViewProjection::Update(ID3D11DeviceContext * deviceContext, HolographicCameraPose^ cameraPose)
{
	if (!initialized)
	{
		TRM::Output::debug("ViewProjection instance not initialized.");
		return;
	}

	m_d3dViewport = CD3D11_VIEWPORT(
		cameraPose->Viewport.Left,
		cameraPose->Viewport.Top,
		cameraPose->Viewport.Width,
		cameraPose->Viewport.Height
	);

	// The projection transform for each frame is provided by the HolographicCameraPose.
	HolographicStereoTransform cameraProjectionTransform = cameraPose->ProjectionTransform;

	// Get a container object with the view and projection matrices for the given
	// pose in the given coordinate system.
	Platform::IBox<HolographicStereoTransform>^ viewTransformContainer = cameraPose->TryGetViewTransform(m_referenceFrame_stationary->CoordinateSystem); //Use the static coordinate system so the object stays put
																																	  // If TryGetViewTransform returns a null pointer, that means the pose and coordinate
	
	bool viewTransformAcquired = viewTransformContainer != nullptr;
	if (viewTransformAcquired)
	{
		// Otherwise, the set of view transforms can be retrieved.
		HolographicStereoTransform viewCoordinateSystemTransform = viewTransformContainer->Value;

		XMStoreFloat4x4(
			&projectionConstantBufferData.projectionTransform[0],
			XMMatrixTranspose(XMLoadFloat4x4((XMFLOAT4X4*)&cameraProjectionTransform.Left)));

		XMStoreFloat4x4(
			&projectionConstantBufferData.projectionTransform[1],
			XMMatrixTranspose(XMLoadFloat4x4((XMFLOAT4X4*)&cameraProjectionTransform.Right)));

		// Update the view matrices. Holographic cameras (such as Microsoft HoloLens) are
		// constantly moving relative to the world. The view matrices need to be updated
		// every frame.
		XMStoreFloat4x4(
			&viewProjectionConstantBufferData.viewProjection[0],
			XMMatrixTranspose(XMLoadFloat4x4((XMFLOAT4X4*)&viewCoordinateSystemTransform.Left) * XMLoadFloat4x4((XMFLOAT4X4*)&cameraProjectionTransform.Left))
		);
		XMStoreFloat4x4(
			&viewProjectionConstantBufferData.viewProjection[1],
			XMMatrixTranspose(XMLoadFloat4x4((XMFLOAT4X4*)&viewCoordinateSystemTransform.Right) * XMLoadFloat4x4((XMFLOAT4X4*)&cameraProjectionTransform.Right))
		);

		float4x4 viewInverse;
		bool left_invertible = Windows::Foundation::Numerics::invert(viewCoordinateSystemTransform.Left, &viewInverse);
		if (left_invertible)
		{
			// For the purposes of this sample, use the camera position as a light source.
			float4 cameraPosition = float4(viewInverse.m41, viewInverse.m42, viewInverse.m43, 0.f);
			float4 lightPosition = cameraPosition + float4(0.f, 0.25f, 0.f, 0.f);

			//cameraPosition = float4(0, 0, 0, 0);
			//lightPosition = float4(0, 0, 0, 0);
			//TRM::debug("Camera Position = " + TRM::Strings::tostring(cameraPosition.x) + "," + TRM::Strings::tostring(cameraPosition.y) + "," + TRM::Strings::tostring(cameraPosition.z));
			XMStoreFloat4(&viewProjectionConstantBufferData.cameraPositions[0], DirectX::XMLoadFloat4((XMFLOAT4*)&cameraPosition));
			XMStoreFloat4(&viewProjectionConstantBufferData.lightPosition, DirectX::XMLoadFloat4((XMFLOAT4*)&lightPosition));
		}
		bool right_invertible = Windows::Foundation::Numerics::invert(viewCoordinateSystemTransform.Right, &viewInverse);
		if (right_invertible)
		{
			// For the purposes of this sample, use the camera position as a light source.
			float4 cameraPosition = float4(viewInverse.m41, viewInverse.m42, viewInverse.m43, 0.f);
			float4 lightPosition = cameraPosition + Windows::Foundation::Numerics::float4(0.f, 0.25f, 0.f, 0.f);

			//cameraPosition = float4(0, 0, 0, 0);
			//lightPosition = float4(0, 0, 0, 0);
			//TRM::debug("Camera Position = " + TRM::Strings::tostring(cameraPosition.x) + "," + TRM::Strings::tostring(cameraPosition.y) + "," + TRM::Strings::tostring(cameraPosition.z));
			XMStoreFloat4(&viewProjectionConstantBufferData.cameraPositions[1], DirectX::XMLoadFloat4((XMFLOAT4*)&cameraPosition));
		}
	}

	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr && viewTransformAcquired) {
		// Update the view and projection matrices.
		if (m_viewProjectionConstantBuffer != nullptr)
		{
			deviceContext->UpdateSubresource(
				m_viewProjectionConstantBuffer,
				0,
				nullptr,
				&viewProjectionConstantBufferData,
				0,
				0
			);
		}
		if (m_projectionConstantBuffer != nullptr)
		{
			deviceContext->UpdateSubresource(
				m_projectionConstantBuffer,
				0,
				nullptr,
				&projectionConstantBufferData,
				0,
				0
			);
		}
	}
}

ID3D11Buffer ** ViewProjection::CurrentViewProjectionTransformBuffer()
{
	return &m_viewProjectionConstantBuffer;
}

/*
ID3D11Buffer ** ViewProjection::CurrentProjectionTransformBuffer()
{
	return &m_projectionConstantBuffer;
}
*/

D3D11_VIEWPORT* ViewProjection::Viewport()
{
	return &m_d3dViewport;
}

Windows::Perception::Spatial::SpatialStationaryFrameOfReference ^ ViewProjection::ReferenceFrame()
{
	return m_referenceFrame_stationary;
}
