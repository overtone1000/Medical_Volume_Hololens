#pragma once

#include "SpatialObject.h"
#include "DebugRenderer.h"
#include "PerspectiveTransform.h"

class IntersectableObject : public SpatialObject
{
public:
	struct Plane
	{
		XMFLOAT3 origin = XMFLOAT3(0,0,0);
		XMFLOAT3 dim1 = XMFLOAT3(0, 0, 0);
		XMFLOAT3 dim2 = XMFLOAT3(0, 0, 0);
	};

	void SetPlanesToCheck(std::vector<Plane> planes);
	void UpdateIntersectionTest(PerspectiveTransform* pt); //call this immediately after UpdateTransform

	bool Intersected();
	float IntersectionDistance();

private:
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