#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include "../Graphics/Common/PerspectiveTransform.h" //"PerspectiveTransform.h"
#include "../D3D/TRM_D3D.h"
using namespace Windows::UI::Input::Spatial;
using namespace Windows::Foundation::Numerics;
using namespace DirectX;

namespace HolographicSpaceCalculations
{
	static XMFLOAT3 meters_ahead(SpatialPointerPose ^ spp, float metersahead)
	{
		// Get the gaze direction relative to the given coordinate system.
		static const float3 headPosition = spp->Head->Position;
		static const float3 headDirection = spp->Head->ForwardDirection;

		XMFLOAT3 head_position = XMFLOAT3(headPosition.x,headPosition.y,headPosition.z);
		XMFLOAT3 head_direction = XMFLOAT3(headDirection.x, headDirection.y, headDirection.z);
		head_direction = TRM::DXMathHelper::xmfloat3_norm(head_direction);
		
		// The hologram is positioned two meters along the user's gaze direction.
		//static const float distanceFromUser = metersahead; // meters
		//static const float3 twoMetersahead = headDirection * distanceFromUser;
		//static const float3 gazeAtTwoMeters = headPosition + twoMetersahead;

		// This will be used as the translation component of the hologram's
		// model transform.
		//return DirectX::XMFLOAT3(gazeAtTwoMeters.x, gazeAtTwoMeters.y, gazeAtTwoMeters.z);
		return  TRM::DXMathHelper::xmfloat3_component_add(head_position, head_direction);
	}
	static XMFLOAT3 meters_ahead(PerspectiveTransform* pt, float metersahead)
	{
		XMFLOAT3 normalized_forward = TRM::DXMathHelper::xmfloat3_norm(pt->GetForward());
		XMFLOAT3 scaled_forward = TRM::DXMathHelper::xmfloat3_component_multiply(normalized_forward, metersahead);
		return TRM::DXMathHelper::xmfloat3_component_add(pt->GetOrigin(), scaled_forward);
	}
};