#pragma once

#include "SpatialObject.h"
#include "..\Common\DebugRenderer.h"
#include "..\Common\PerspectiveTransform.h"
#include <mutex>

//This should be the next class above spatial object to allow for structures that aren't models and don't require spatial manipulation. The Button class is a good example of this.

/*This class expands the intersectable SpatialObject class to include intersection functionality.
This includes gaze-intersection tests and virtual voids (for event behavior) regarding focus and interactions.*/
class IntersectableObject : public SpatialObject
{
public:
	struct Plane
	{
		XMFLOAT3 origin = XMFLOAT3(0,0,0);
		XMFLOAT3 dim1 = XMFLOAT3(0, 0, 0);
		XMFLOAT3 dim2 = XMFLOAT3(0, 0, 0);
	};

	void SetModelSpacePlanesToCheck(std::vector<Plane> planes);
	void Update(long long currenttime, PerspectiveTransform* head_perspective); //call this immediately after UpdateTransform

	bool IsIntersected();
	float IntersectionDistance();

	static IntersectableObject* GetFocusedObject();
	static void BeginFocusCheck();
	static void FinishFocusCheck(long long currenttime);
	
public:
	virtual void AcquiredFocus(long long currenttime) = 0;
	virtual void LostFocus(long long currenttime) = 0;
	virtual void Pressed(long long currenttime) = 0;
	virtual void Released(long long currenttime) = 0;

private:
	//void AcquiredNearestIntersection(long long currenttime);
	//void LostNearestIntersection(long long currenttime);

protected:
	bool is_pressed = false;
	bool is_focused = false;
	std::mutex state_mutex;
private:
	static IntersectableObject* focused_object;
	static IntersectableObject* previous_focused_object;
	static IntersectableObject* next_focused_object;

	std::vector<Plane> planes_to_check;
	struct RayPlaneIntersectionSolution
	{
		bool exists;
		XMFLOAT3 rayplanespace_intersection; //x is the lerp along the line, y is the lerp along the first two plane points, z is the lerp along the first and third plane points
	};
	static RayPlaneIntersectionSolution RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, Plane p);
	
	bool intersected = false;
	float intersectiondistance = FLT_MAX;


protected:
	DebugRenderer debug_renderer;
};