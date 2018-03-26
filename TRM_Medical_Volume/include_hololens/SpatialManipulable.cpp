#include "pch.h"
#include "SpatialManipulable.h"

void SpatialManipulable::AttachToHead()
{
	attached_to_head = true;
	attachment_initialized=false;
	
}

void SpatialManipulable::DetachFromHead()
{
	attached_to_head = false;
}

void SpatialManipulable::ToggleHeadAttachment()
{
	attached_to_head = !attached_to_head;
	attachment_initialized = false;
}

void SpatialManipulable::SetDistanceFromHead(float distance)
{
	distance_from_head = distance;
}

float SpatialManipulable::DistanceFromHead()
{
	return distance_from_head;
}

float SpatialManipulable::PositionCoefficient()
{
	return position_coefficient;
}

float SpatialManipulable::ScalingCoefficient()
{
	return scaling_coefficient;
}

void SpatialManipulable::Update(PerspectiveTransform* pt, long long currenttime)
{
	if (attached_to_head)
	{
		Transform_Transition::TransformState ts = SpatialObject::GetFinalTransform();
		Transform_Transition::TransformParameters tp = SpatialObject::GetFinalTransform().transform;

		if (attachment_initialized)
		{
			//TRM_utils::debug("Attached to head. Updating final state.");
			
			tp.head_view_when_positioned = *pt;
			
			tp.position = HolographicSpaceCalculations::meters_ahead(pt, distance_from_head);
			SpatialObject::ChangeTransformFinalState(&tp);
		}
		else
		{
			TRM_utils::debug("Attached to head. Initializing.");
			
			distance_from_head = DXMathHelper::xmfloat3_length(DXMathHelper::xmfloat3_component_subtract(tp.position, pt->GetOrigin()));
			
			//tp.inherent_model_rotation.SetInherentRotationFromPerspective(pt->GetOrigin(), pt->GetForward(), pt->GetUp());
			//tp.inherent_model_rotation.Set(pt->GetOrigin(), pt->GetForward(), pt->GetUp());
			tp.head_view_when_positioned = *pt;
			tp.inherent_model_rotation.Set(XMFLOAT3(0, 0, 0), pt->GetForward(), pt->GetUp());
			tp.position = HolographicSpaceCalculations::meters_ahead(pt, distance_from_head);
			
			SpatialObject::SetTransform_1secTransition(&tp, currenttime);

			attachment_initialized = true;
		}
	}
}
