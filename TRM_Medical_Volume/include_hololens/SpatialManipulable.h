#pragma once

#include "IntersectableObject.h"
#include "transform_transition.h"
#include "HolographicSpaceCalculations.h"


/*This class also expands the SpatialManipulable class to allow all children to have their position/rotation manipulated.
*/
class SpatialManipulable : public IntersectableObject
{
private:
	bool attached_to_head = false;
	float distance_from_head = 0.5f;

	float position_coefficient = 1.0f;
	float scaling_coefficient = 0.1f;

	bool attachment_initialized = false;

public:
	void AttachToHead();
	void DetachFromHead();
	void ToggleHeadAttachment();
	void SetDistanceFromHead(float distance);
	float DistanceFromHead();
	float PositionCoefficient();
	float ScalingCoefficient();
	void Update(PerspectiveTransform* pt, long long currenttime);
};