#include "pch.h"
#include "Button.h"

Button::Button()
{
	
}

Button::~Button()
{
}

void Button::InitializeButton(ID3D11Device * device)
{
	SpatialObject::InitializeSpatialObject(device, XMFLOAT3(0, 0, 0));

	initialized = true;
}

void Button::ReleaseResources()
{
	SpatialObject::ReleaseResources();
}

void Button::Update(long long currenttime, XMFLOAT3 head_position, XMFLOAT3 gaze_direction)
{
	if (!(rendering_enabled && initialized))
	{
		return;
	}
	SpatialObject::UpdateModelTransform(currenttime);
	IntersectableObject::UpdateIntersectionTest(head_position, gaze_direction);
}

void Button::Render(ID3D11DeviceContext* deviceContext)
{
	if (!(rendering_enabled && initialized))
	{
		return;
	}

	SpatialObject::UpdateSpatialBuffer(deviceContext);
}
