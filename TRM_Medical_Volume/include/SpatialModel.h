#pragma once


#include "IntersectableObject.h"

using namespace DirectX;

/*This class expands the IntersectableObject class to map a quadrilateral pyramid to a scalar field.
This class does not contain the functionality to populate or manipulate the scalar field.
Child classes will further refine the shape of the volume.*/
class SpatialModel : public IntersectableObject
{
	//For now, spatial models dont react to focus or tapping.
public:
	void AcquiredFocus(long long currenttime) {};
	void LostFocus(long long currenttime) {};
	void Pressed(long long currenttime) {};
	void Released(long long currenttime) {};

public:
	virtual ~SpatialModel() {};

protected:
	void InitializeTexurespaceParameters();
	struct Plane
	{
		Plane(unsigned int x, unsigned int y, unsigned int z)
		{
			indices[0] = x;
			indices[1] = y;
			indices[2] = z;
		}
		unsigned int indices[3];
	};
	struct PlaneCornerIndices
	{
		Plane Front1;
		Plane Back1;
		Plane Left1;
		Plane Right1;
		Plane Top1;
		Plane Bottom1;
	};
	static const PlaneCornerIndices cornerplanes;
	static const XMFLOAT4 texturespace_corners[8];
	static const XMFLOAT4 texturespace_center;
	static const XMFLOAT4 texturespace_origin;
	static const XMFLOAT3 texturespace_dimensions;
	struct SpatialParameters
	{
		bool right_handed;
		XMVECTOR origin;
		//XMVECTOR center;
		XMVECTOR corners[8];
		std::vector<Plane> plane_corner_indices;
		XMFLOAT3 get_plane_point(unsigned int plane_index, unsigned int point_index)
		{
			XMFLOAT3 retval;
			XMStoreFloat3(&retval, corners[plane_corner_indices[plane_index].indices[point_index]]);
			return retval;
		}
	};

public:

	struct ModelParameters
	{
		unsigned int voxelcounts[3];
		SpatialConfiguration::ModelTypes type;
	};
	

public:
	
	void ReleaseResources();
	
	//These mandatory functions MUST be called from the child class for spatialmodel functionality
	void InitializeSpatialModel(ID3D11Device* device, ModelParameters model_parameters); //call this in the child's initialization function
	

	//These functions are available only to the child class and expose the buffers for binding to shaders
	ID3D11Buffer** ModelTextureTransformBuffer();




protected:

	ModelParameters model_parameters;

	//static SpatialModel_Primitives texturespace_primitives;
	//SpatialModel_Primitives modelspace_primitives;
	static SpatialParameters texturespace_parameters;
	SpatialParameters modelspace_parameters;



	

public:
	//Transform functions
	XMFLOAT3 Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector);
	

	//Spatial functions

	bool Texturespace_Modelspace_Handedness_IsOpposite();
	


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

public:
	//Transforms
	virtual XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector) = 0;
	virtual XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector) = 0;
	virtual XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector) = 0;

	static XMMATRIX CreateLinearTransform(XMFLOAT3 from_origin, XMFLOAT3 to_origin,
		XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions,
		XMFLOAT3 from_to_to_normals[3]);
};