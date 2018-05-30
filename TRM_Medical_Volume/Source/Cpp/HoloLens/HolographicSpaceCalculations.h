#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "PerspectiveTransform.h"
using namespace Windows::UI::Input::Spatial;
using namespace Windows::Foundation::Numerics;
using namespace DirectX;

namespace HolographicSpaceCalculations
{
	static XMFLOAT3 meters_ahead(SpatialPointerPose ^ spp, float metersahead)
	{
		// Get the gaze direction relative to the given coordinate system.
		const float3 headPosition = spp->Head->Position;
		const float3 headDirection = spp->Head->ForwardDirection;

		// The hologram is positioned two meters along the user's gaze direction.
		static const float distanceFromUser = metersahead; // meters
		const float3 gazeAtTwoMeters = headPosition + (distanceFromUser * headDirection);

		// This will be used as the translation component of the hologram's
		// model transform.
		return DirectX::XMFLOAT3(gazeAtTwoMeters.x, gazeAtTwoMeters.y, gazeAtTwoMeters.z);
	}
	static XMFLOAT3 meters_ahead(PerspectiveTransform* pt, float metersahead)
	{
		XMFLOAT3 normalized_forward = DXMathHelper::xmfloat3_norm(pt->GetForward());
		XMFLOAT3 scaled_forward = DXMathHelper::xmfloat3_component_multiply(normalized_forward, metersahead);
		return DXMathHelper::xmfloat3_component_add(pt->GetOrigin(), scaled_forward);
	}
};