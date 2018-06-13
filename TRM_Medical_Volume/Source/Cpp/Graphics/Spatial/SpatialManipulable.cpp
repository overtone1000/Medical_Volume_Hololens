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

void SpatialManipulable::DeltaDistanceFromHead(float change)
{
	float distance = DistanceFromHead() + change*distance_from_head_coefficient;
	SetDistanceFromHead(distance);
}

void SpatialManipulable::SetDistanceFromHead(float distance)
{
	if (distance > maximum_distance_from_head)
	{
		distance = maximum_distance_from_head;
	}
	else if (distance < minimum_distance_from_head)
	{
		distance = minimum_distance_from_head;
	}
	distance_from_head = distance;
}

float SpatialManipulable::DistanceFromHead()
{
	return distance_from_head;
}

float SpatialManipulable::SlicePositionCoefficient()
{
	return slice_position_coefficient;
}

float SpatialManipulable::ScalingCoefficient()
{
	return scaling_coefficient;
}

void SpatialManipulable::Update(PerspectiveTransform* head_perspective, long long currenttime)
{
	//Before spatial manipulation is performed, update intersection test.
	IntersectableObject::Update(currenttime, head_perspective);

	if (attached_to_head)
	{
		Transform_Transition::TransformState ts = SpatialObject::GetFinalTransform();
		Transform_Transition::TransformParameters tp = ts.transform;

		if (attachment_initialized)
		{
			//TRM::Output::debug("Attached to head. Updating final state.");
			
			tp.head_view_when_positioned = *head_perspective;
			
			tp.position = HolographicSpaceCalculations::meters_ahead(head_perspective, distance_from_head);
			SpatialObject::ChangeTransformFinalState(&tp);
		}
		else
		{
			TRM::Output::debug("Attached to head. Initializing.");
			
			distance_from_head = TRM::DXMathHelper::xmfloat3_length(TRM::DXMathHelper::xmfloat3_component_subtract(tp.position, head_perspective->GetOrigin()));
			
			//tp.inherent_model_rotation.SetInherentRotationFromPerspective(pt->GetOrigin(), pt->GetForward(), pt->GetUp());
			//tp.inherent_model_rotation.Set(pt->GetOrigin(), pt->GetForward(), pt->GetUp());
			//tp.head_view_when_positioned = *pt;
			tp.SetFromPerspective(head_perspective);
			tp.position = HolographicSpaceCalculations::meters_ahead(head_perspective, distance_from_head);
			
			SpatialObject::SetTransform_1secTransition(&tp, currenttime);

			attachment_initialized = true;
		}
	}
	if (rotation_needed)
	{
		rotation_mutex.lock();
		Transform_Transition::TransformState ts = SpatialObject::GetFinalTransform();
		Transform_Transition::TransformParameters tp = ts.transform;
		tp.Rotate(head_perspective, rotation_component_vector);
		SpatialObject::ChangeTransformFinalState(&tp);
		rotation_component_vector = XMFLOAT3(0, 0, 0);
		rotation_needed = false;
		rotation_mutex.unlock();
	}
}

void SpatialManipulable::Rotate(XMFLOAT3 roll_pitch_yaw)
{
	rotation_mutex.lock();
	roll_pitch_yaw = TRM::DXMathHelper::xmfloat3_component_multiply(roll_pitch_yaw, rotation_coefficient);
	rotation_component_vector=TRM::DXMathHelper::xmfloat3_component_add(roll_pitch_yaw, rotation_component_vector);
	rotation_needed = true;
	rotation_mutex.unlock();
}
