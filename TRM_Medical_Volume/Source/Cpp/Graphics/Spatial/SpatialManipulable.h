#pragma once

#include "IntersectableObject.h"
#include "transform_transition.h"
#include "..\..\HoloLens\HolographicSpaceCalculations.h"
#include "mutex"

/*This class also expands the SpatialManipulable class to allow all children to have their position/rotation manipulated.
*/
class SpatialManipulable : 
	public IntersectableObject
{
private:
	bool attached_to_head = false;
	float distance_from_head = 0.5f;

	float distance_from_head_coefficient = -1.0f;
	float slice_position_coefficient = 1.0f;
	float scaling_coefficient = 0.1f;
	float rotation_coefficient = XM_PI/2.0f;

	float minimum_distance_from_head = 0.25f;
	float maximum_distance_from_head = 10.0f;

	std::mutex rotation_mutex;
	bool rotation_needed = false;
	XMFLOAT3 rotation_component_vector = XMFLOAT3(0, 0, 0);

	bool attachment_initialized = false;

public:
	void AttachToHead();
	void DetachFromHead();
	void ToggleHeadAttachment();
	void DeltaDistanceFromHead(float change);
	void SetDistanceFromHead(float distance);
	float DistanceFromHead();
	float SlicePositionCoefficient();
	float ScalingCoefficient();
	void Update(PerspectiveTransform* head_perspective, long long currenttime);
	void Rotate(XMFLOAT3 roll_pitch_yaw);
};