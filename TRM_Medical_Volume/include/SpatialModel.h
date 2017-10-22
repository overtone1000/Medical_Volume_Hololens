#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <DXMathHelper.h>
#include <Transform_Transition.h>
#include "DebugRenderer.h"

using namespace DirectX;

class SpatialModel
{

protected:
	void InitializeTexurespaceParameters();
	struct Plane
	{
		unsigned int indices[3];
	};
	static const Plane plane_corner_indices[6];
	static const XMFLOAT4 texturespace_corners[8];
	static const XMFLOAT4 texturespace_center;
	static const XMFLOAT4 texturespace_origin;
	static const XMFLOAT3 texturespace_dimensions;
	struct SpatialParameters
	{
		bool right_handed;
		XMVECTOR origin;
		XMVECTOR center;
		XMVECTOR corners[8];
		XMFLOAT3 get_plane_point(unsigned int plane_index, unsigned int point_index)
		{
			XMFLOAT3 retval;
			XMStoreFloat3(&retval, corners[plane_corner_indices[plane_index].indices[point_index]]);
			return retval;
		}
	};

public:
	enum ModelTypes
	{
		RegularGrid,
		SectionedPyramid
	};
	struct ModelParameters
	{
		unsigned int voxelcounts[3];
		ModelTypes type;
	};
	

public:
	
	void ReleaseResources();
	
	void EnableRendering();
	void DisableRendering();
	bool RenderingEnabled();

	//These functions are available only to the child class and expose the buffers for binding to shaders
	ID3D11Buffer** ModelTextureTransformBuffer();
	ID3D11Buffer** ModelWorldTransformBuffer();

	bool Intersected();
	float IntersectionDistance();

private:
	bool rendering_enabled = true;

protected:

	ModelParameters model_parameters;

	//static SpatialModel_Primitives texturespace_primitives;
	//SpatialModel_Primitives modelspace_primitives;
	static SpatialParameters texturespace_parameters;
	SpatialParameters modelspace_parameters;

	DebugRenderer debug_renderer;

	//These mandatory functions MUST be called from the child class for spatialmodel functionality
	void InitializeSpatialModel(ID3D11Device* device, ModelParameters model_parameters); //call this in the child's initialization function
	bool UpdateSpatialBuffer(ID3D11DeviceContext* deviceContext); //call this at the end of the child's updatebuffers function (i.e. at the beginning of the child's Render function)
	void UpdateModelTransform(long long  currenttime); //call this at the beginning of the child's update function
	void UpdateIntersectionTest(XMFLOAT3 headposition, XMFLOAT3 gazedirection); //call this immediately after UpdateTransform

private:
	void UpdateModelTransform(Transform_Transition::TransformState state); //call this at the beginning of the child's update function

	struct RayPlaneIntersectionSolution
	{
		bool exists;
		XMFLOAT3 rayplanespace_intersection; //x is the lerp along the line, y is the lerp along the first two plane points, z is the lerp along the first and third plane points
	};
	RayPlaneIntersectionSolution RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, XMFLOAT3 p1, XMFLOAT3 p2, XMFLOAT3 p3);

public:
	//Transform functions
	XMFLOAT3 Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector);
	

	//Spatial functions
	XMFLOAT3 Modelspace_Center();
	bool Texturespace_Modelspace_Handedness_IsOpposite();
	

	//Transitioner functions
	void SetPosition(DirectX::XMFLOAT3 position, long long time);
	void SetPosition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime);
	void SetTransform(Transform_Transition::TransformParameters new_transform, long long  currenttime, long long  transitiontime);
	Transform_Transition::TransformState GetCurrentTransform(long long currenttime);
	XMFLOAT3 GetNextPosition();

private:
	//These functions are publicly available from the child class
	bool intersected = false;
	float intersectiondistance = FLT_MAX;

	Transform_Transition transitioner;

protected:
#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct StaticTransforms
	{
		XMMATRIX textureToModelspace = XMMatrixIdentity();
		XMMATRIX textureToModelspace_normal = XMMatrixIdentity();
		XMMATRIX modelToTexturespace = XMMatrixIdentity();
		XMMATRIX modelToTexturespace_normal = XMMatrixIdentity();
		unsigned int model_dimensions[4];
	};
	static_assert((sizeof(StaticTransforms) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");

	StaticTransforms stransforms_for_DXfunctions;
	ID3D11Buffer* m_modeltexturetransformbuffer=nullptr;
	
#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct DynamicTransforms
	{
		XMMATRIX modelToWorld = XMMatrixIdentity();
		XMMATRIX modelToWorld_normal = XMMatrixIdentity();
		XMMATRIX worldToModel = XMMatrixIdentity();
		XMMATRIX worldToModel_normal = XMMatrixIdentity();
	};
	static_assert((sizeof(DynamicTransforms) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	DynamicTransforms dtransforms_for_DXfunctions;
	DynamicTransforms dtransforms_for_shaders;

	//this only needs to be updated when changed
	bool update_transform_buffer = true;
	ID3D11Buffer* m_modelworldtransformbuffer=nullptr;

public:
	//Transforms
	virtual XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector) = 0;
	virtual XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector) = 0;
	virtual XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector) = 0;
};