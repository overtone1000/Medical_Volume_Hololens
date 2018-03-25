#include "pch.h"
#include "SpatialManipulable.h"

void SpatialManipulable::AttachToHead()
{
	attached_to_head = true;
	attachment_initialized=true;
	
}

void SpatialManipulable::DetachFromHead()
{
	attached_to_head = false;
}

void SpatialManipulable::ToggleHeadAttachment()
{
	attached_to_head = !attached_to_head;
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
		if (attachment_initialized)
		{
			Transform_Transition::TransformState ts = SpatialObject::GetFinalTransform();
			Transform_Transition::TransformParameters tp = SpatialObject::GetFinalTransform().transform;
			tp.head_view_when_positioned = *pt;
			tp.position = HolographicSpaceCalculations::meters_ahead(pt, distance_from_head);
			SpatialObject::ChangeTransformFinalState(&tp);
		}
		else
		{
			Transform_Transition::TransformState ts = SpatialObject::GetFinalTransform();
			Transform_Transition::TransformParameters tp = SpatialObject::GetFinalTransform().transform;
			tp.head_view_when_positioned = *pt;
			tp.position = HolographicSpaceCalculations::meters_ahead(pt, distance_from_head);
			SpatialObject::SetTransform_1secTransition(&tp, currenttime);

			attachment_initialized = true;
		}
	}
}
