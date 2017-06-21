#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <DXMathHelper.h>
#include <Transform_Transition.h>

using namespace DirectX;

class RegularGrid_SpatialModel
{

public:
	RegularGrid_SpatialModel();
	~RegularGrid_SpatialModel();

protected:
	bool UpdateSpatialBuffer(ID3D11DeviceContext* deviceContext);
	void ReleaseResources();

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

	void Initialize(ID3D11Device* device, RegularGridSpatialParameters spatial_parameters);

public:
	XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector);
	XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector);
	XMFLOAT3 Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector);
	XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector); //Needs to be done?

	XMFLOAT3 Modelspace_Center();

	bool Texturespace_Modelspace_Handedness_IsOpposite();

	ID3D11Buffer** ModelTextureTransformBuffer();
	ID3D11Buffer** ModelWorldTransformBuffer();

private:
#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct TransformData
	{
		XMMATRIX textureToModelspace;
		XMMATRIX textureToModelspace_normal;
		XMMATRIX modelToTexturespace;
		XMMATRIX modelToTexturespace_normal;
		unsigned int model_dimensions[4];
	};
	ID3D11Buffer* m_modeltexturetransformbuffer;
	static_assert((sizeof(TransformData) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");


#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct DynamicTransforms
	{
		XMMATRIX worldToModel;
		XMMATRIX worldToModel_normal;
		XMMATRIX modelToWorld;
		XMMATRIX modelToWorld_normal;
	};
	static_assert((sizeof(DynamicTransforms) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	DynamicTransforms dtransforms;

	//this only needs to be updated when changed
	bool update_transform_buffer = true;
	ID3D11Buffer* m_modelworldtransformbuffer;

private:

	void ConfigureTransforms();

	XMFLOAT3 modelspace_model_center = XMFLOAT3();

	void Define_Modelspace_to_Texturespace_Transform();
	XMMATRIX Modelspace_to_Texturespace_Transform = XMMatrixIdentity();
	XMMATRIX Modelspace_to_Texturespace_Transform_Normal = XMMatrixIdentity();

	void Define_Texturespace_to_Modelspace_Transform();
	XMMATRIX Texturespace_to_Modelspace_Transform = XMMatrixIdentity();
	XMMATRIX Texturespace_to_Modelspace_Transform_Normal = XMMatrixIdentity();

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


public:
	void SetPosition(DirectX::XMFLOAT3 position, long long time);
	void SetPosition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime);
	void SetTransform(Transform_Transition::TransformParameters new_transform, long long  currenttime, long long  transitiontime);

protected:
	Transform_Transition transitioner;
	XMFLOAT3 GetNextPosition();
	void UpdateModelTransform(long long  currenttime);
};