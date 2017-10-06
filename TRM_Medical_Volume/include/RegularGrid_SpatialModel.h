#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <DXMathHelper.h>
#include <Transform_Transition.h>
#include <ViewProjection.h>
#include "DebugRenderer.h"

using namespace DirectX;

class SpatialModel_Primitives
{
public:
	SpatialModel_Primitives();
	SpatialModel_Primitives(XMMATRIX* Texturespace_To_Desiredspace);
	~SpatialModel_Primitives();
	XMFLOAT4 corners_xmf[8];
	XMVECTOR corners[8];
	XMVECTOR center;
	XMFLOAT3 center_xmf3;
private:
	void InitializeToTexturespace();
public:
	struct Plane
	{
		int indices[3];
	};
	XMFLOAT3 get_plane_point(int plane_index, int point_index);
	static const Plane plane_corner_indices[6];
	static const XMFLOAT4 texturespace_corners[8];
	static const XMFLOAT4 texturespace_center;
};

class RegularGrid_SpatialModel
{

public:
	RegularGrid_SpatialModel();
	~RegularGrid_SpatialModel();

	void EnableRendering();
	void DisableRendering();

protected:

	DebugRenderer debug_renderer;

	bool rendering_enabled = true;

	ViewProjection* view_projection;

	struct RegularGridSpatialParameters
	{
		unsigned int model_voxelcounts[3];
		XMFLOAT3 model_voxeldimensions;
		XMFLOAT3 model_origin;
		XMFLOAT3 model_directions[3];
		float scale_ratio;
		bool modelspace_is_righthanded;
		bool texturespace_is_righthanded;
	};

	//These mandatory functions MUST be called from the child class for spatialmodel functionality
	void InitializeSpatialModel(ID3D11Device* device, RegularGridSpatialParameters spatial_parameters); //call this in the child's initialization function
	bool UpdateSpatialBuffer(ID3D11DeviceContext* deviceContext); //call this at the end of the child's updatebuffers function (i.e. at the beginning of the child's Render function)
	void UpdateModelTransform(long long  currenttime); //call this at the beginning of the child's update function
	void UpdateIntersectionTest(XMFLOAT3 headposition, XMFLOAT3 gazedirection); //call this immediately after UpdateTransform
	void ReleaseResources();

	//These functions are available only to the child class and expose the buffers for binding to shaders
	ID3D11Buffer** ModelTextureTransformBuffer();
	ID3D11Buffer** ModelWorldTransformBuffer();

private:
	void UpdateModelTransform(Transform_Transition::TransformState state); //call this at the beginning of the child's update function

	struct RayPlaneIntersectionSolution
	{
		bool exists;
		XMFLOAT3 rayplanespace_intersection; //x is the lerp along the line, y is the lerp along the first two plane points, z is the lerp along the first and third plane points
	};
	RayPlaneIntersectionSolution RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, XMFLOAT3 p1, XMFLOAT3 p2, XMFLOAT3 p3);

public:
	bool Intersected();
	float IntersectionDistance();

	//Transform functions
	XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector);
	XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector);
	XMFLOAT3 Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector);
	XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector);
	//XMFLOAT3 Worldspace_to_Modelspace(XMFLOAT3 voxelspace_vector);
	//XMFLOAT3 Modelspace_to_worldspace(XMFLOAT3 voxelspace_vector);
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
	bool intersected=false;
	float intersectiondistance = FLT_MAX;

	Transform_Transition transitioner;	

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct StaticTransforms
	{
		XMMATRIX textureToModelspace = XMMatrixIdentity();
		XMMATRIX textureToModelspace_normal = XMMatrixIdentity();
		XMMATRIX modelToTexturespace = XMMatrixIdentity();
		XMMATRIX modelToTexturespace_normal = XMMatrixIdentity();
		unsigned int model_dimensions[4];
	};
	ID3D11Buffer* m_modeltexturetransformbuffer;
	static_assert((sizeof(StaticTransforms) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");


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

	static SpatialModel_Primitives texturespace_primitives;
	SpatialModel_Primitives modelspace_primitives;

	//this only needs to be updated when changed
	bool update_transform_buffer = true;
	ID3D11Buffer* m_modelworldtransformbuffer;

	void ConfigureTransforms();

	StaticTransforms stransforms_for_DXfunctions;

	void Define_Modelspace_to_Texturespace_Transform();
	//XMMATRIX Modelspace_to_Texturespace_Transform = XMMatrixIdentity();
	//XMMATRIX Modelspace_to_Texturespace_Transform_Normal = XMMatrixIdentity();

	void Define_Texturespace_to_Modelspace_Transform();
	//XMMATRIX Texturespace_to_Modelspace_Transform = XMMatrixIdentity();
	//XMMATRIX Texturespace_to_Modelspace_Transform_Normal = XMMatrixIdentity();

	void Define_Voxelspace_to_Texturespace_Transform();
	XMMATRIX Voxelspace_to_Texturespace_Transform = XMMatrixIdentity();

	void Define_Voxelspace_to_Modelspace_Transform();
	XMMATRIX Voxelspace_to_Modelspace_Transform = XMMatrixIdentity();
	XMMATRIX CreateTransform(XMFLOAT3 from_origin, XMFLOAT3 to_origin,
		XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions,
		XMFLOAT3 from_to_to_normals[3]);

	XMFLOAT3 modelspace_origin();
	XMFLOAT3 modelspace_dimensions();
	XMFLOAT3 texturespace_origin();
	XMFLOAT3 texturespace_dimensions();

	RegularGridSpatialParameters spatial_parameters;
};