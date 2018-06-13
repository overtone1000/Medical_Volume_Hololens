#include "pch.h"
#include "IntersectableObject.h"

IntersectableObject* IntersectableObject::focused_object = nullptr;
IntersectableObject* IntersectableObject::next_focused_object = nullptr;
IntersectableObject* IntersectableObject::previous_focused_object = nullptr;

void IntersectableObject::SetModelSpacePlanesToCheck(std::vector<Plane> planes)
{
	planes_to_check=std::vector<Plane>(planes);
}

void IntersectableObject::Update(long long currenttime, PerspectiveTransform* head_perspective)
{
	//Before the intersection test has been updated, update the underlying SpatialObject.
	SpatialObject::UpdateCurrentTime(currenttime, head_perspective);

	//XMVECTOR describing the plane coefficients (A, B, C, D) for the plane equation Ax+By+Cz+D=0

	//normalize gazedirection
	XMFLOAT3 gazedirection = head_perspective->GetForward();
	XMVECTOR gazedir_v = XMLoadFloat3(&gazedirection);
	gazedir_v = XMVector4Normalize(gazedir_v);
	XMStoreFloat3(&gazedirection, gazedir_v);

	XMFLOAT3 headposition = head_perspective->GetOrigin();
	XMFLOAT4 worldspace_points[2];
	worldspace_points[0] = XMFLOAT4(
		headposition.x,
		headposition.y,
		headposition.z,
		1.0f);
	worldspace_points[1] = XMFLOAT4(
		headposition.x + gazedirection.x,
		headposition.y + gazedirection.y,
		headposition.z + gazedirection.z,
		1.0f);

	XMFLOAT3 cursor;
	cursor.x = worldspace_points[1].x;
	cursor.y = worldspace_points[1].y;
	cursor.z = worldspace_points[1].z;

	//debug_renderer.AddCursor(cursor, 0.05, XMFLOAT4(1, 0, 0, 1));

	XMVECTOR mspace_points[2];

	for (int n = 0; n < 2; n++)
	{
		mspace_points[n] = XMLoadFloat4(&worldspace_points[n]);
		mspace_points[n] = XMVector4Transform(mspace_points[n], dtransforms_for_DXfunctions.worldToObject);
		//tspace_points[n] = XMVector4Transform(tspace_points[n], Modelspace_to_Texturespace_Transform);
	}

	intersected = false;
	intersectiondistance = FLT_MAX;

	for (auto it=planes_to_check.begin(); it!=planes_to_check.end();it++)
	{
		XMFLOAT3 l1, l2;
		XMFLOAT3 p1, p2, p3;
		
		XMStoreFloat3(&l1, mspace_points[0]);
		XMStoreFloat3(&l2, mspace_points[1]);

		RayPlaneIntersectionSolution solution = RayPlaneIntersection(l1, l2,*it);

		if (
			solution.rayplanespace_intersection.x > 0 &&
			solution.rayplanespace_intersection.y >= 0 &&
			solution.rayplanespace_intersection.y <= 1 &&
			solution.rayplanespace_intersection.z >= 0 &&
			solution.rayplanespace_intersection.z <= 1)
		{
			XMFLOAT3 result;
			result = TRM::DXMathHelper::xmfloat3_component_subtract(l2, l1);
			result = TRM::DXMathHelper::xmfloat3_component_multiply(result, solution.rayplanespace_intersection.x);
			result = TRM::DXMathHelper::xmfloat3_component_add(l1, result);
			XMVECTOR result_wspace = XMLoadFloat3(&result);
			result_wspace.m128_f32[3] = 1;
			result_wspace = XMVector4Transform(result_wspace, dtransforms_for_DXfunctions.objectToWorld);

			XMFLOAT3 result_wspace_xmf3;
			XMStoreFloat3(&result_wspace_xmf3, result_wspace);

			XMFLOAT3 difference = TRM::DXMathHelper::xmfloat3_component_subtract(result_wspace_xmf3, headposition);
			float distance = TRM::DXMathHelper::xmfloat3_length(difference);

			//debug_renderer.AddCursor(result_wspace_xmf3, 0.05, XMFLOAT4(1, 1, 1, 1));

			/*
			for (int n = 0; n < 8; n++)
			{
				XMFLOAT3 corner_wspace_xmf3;
				XMVECTOR corner_wspace = XMVector4Transform(modelspace_parameters.corners[n], dtransforms_for_DXfunctions.objectToWorld);
				XMStoreFloat3(&corner_wspace_xmf3, corner_wspace);
				debug_renderer.AddCursor(corner_wspace_xmf3, 0.05, XMFLOAT4(0, 0, 1, 1));
			}
			*/

			intersected = true;
			
			if (distance < intersectiondistance)
			{
				intersectiondistance = distance;
			}

			if (next_focused_object)
			{
				if (next_focused_object->IntersectionDistance() < this->IntersectionDistance())
				{
					next_focused_object = this;
				}
			}
			else
			{
				next_focused_object = this;
			}
		}
	}
}

bool IntersectableObject::IsIntersected()
{
	return intersected;
}
float IntersectableObject::IntersectionDistance()
{
	return intersectiondistance;
}

IntersectableObject * IntersectableObject::GetFocusedObject()
{
	return focused_object;
}

void IntersectableObject::BeginFocusCheck()
{
	previous_focused_object = focused_object;
	next_focused_object = nullptr;
}

void IntersectableObject::FinishFocusCheck(long long currenttime)
{
	if (next_focused_object != focused_object)
	{
		focused_object = next_focused_object;

		if (previous_focused_object)
		{
			previous_focused_object->LostFocus(currenttime);
			//previous_focused_object->LostNearestIntersection(currenttime);
		}
		if (focused_object)
		{
			//focused_object->AcquiredNearestIntersection(currenttime);
			focused_object->AcquiredFocus(currenttime);
		}
	}
}

//void IntersectableObject::AcquiredNearestIntersection(long long currenttime)
//{
//}

//void IntersectableObject::LostNearestIntersection(long long currenttime)
//{
//	LostFocus(currenttime);
//}
IntersectableObject::RayPlaneIntersectionSolution IntersectableObject::RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, Plane p)
{

	//ray_plane_solution is not in a cartesian space; rayplane_solution.rayplanespace_position[0] is the lerp quantity starting at S_tex with a spatial derivative of K_tex
	//in other words, the position is S_tex + position[0]*K_tex

	RayPlaneIntersectionSolution retval;

	XMMATRIX A;
	XMVECTOR B;

	//A.r[0]={ l2.x-l1.x, p2.x - p1.x, p3.x - p1.x, 0 };
	//A.r[1] = { l2.y - l1.y, p2.y - p1.y, p3.y - p1.y, 0 };
	//A.r[2] = { l2.z - l1.z, p2.z - p1.z, p3.z - p1.z, 0 };
	A.r[0] = { l1.x - l2.x,l1.y - l2.y,l1.z - l2.z,0 };
	A.r[1] = { p.dim1.x - p.origin.x,p.dim1.y - p.origin.y,p.dim1.z - p.origin.z,0 };
	A.r[2] = { p.dim2.x - p.origin.x, p.dim2.y - p.origin.y, p.dim2.z - p.origin.z,0 };
	A.r[3] = { 0,0,0,1 };

	B = { l1.x - p.origin.x, l1.y - p.origin.y, l1.z - p.origin.z };

	XMVECTOR vdet;

	XMMATRIX invA = XMMatrixInverse(&vdet, A);

	float det = vdet.m128_f32[0];

	if (det != 0)
	{
		retval.exists = true;
		XMVECTOR rayplanespace_position = XMVector3Transform(B, invA);
		XMStoreFloat3(&retval.rayplanespace_intersection, rayplanespace_position);
	}
	else
	{
		retval.exists = false;
		retval.rayplanespace_intersection = XMFLOAT3(NAN, NAN, NAN);
	}
	return retval;
}