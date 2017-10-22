#pragma once

#include "SpatialModel.h"

class RegularGrid : public SpatialModel
{

public:
	RegularGrid();
	~RegularGrid();

	struct RegularGridSpatialParameters
	{
		unsigned int model_voxelcounts[3];
		XMFLOAT3 model_voxeldimensions;
		XMFLOAT3 model_origin;
		XMFLOAT3 model_directions[3];
		float scale_ratio;
		bool modelspace_is_righthanded;
		//bool texturespace_is_righthanded;
	};

	//These mandatory functions MUST be called from the child class for spatialmodel functionality
	void InitializeSpatialModel(ID3D11Device* device, RegularGridSpatialParameters spatial_parameters); //call this in the child's initialization function
	
protected:

	//RegularGridSpatialParameters rg_spatial_parameters;
	XMFLOAT3 modelspace_dimensions(RegularGridSpatialParameters rg_spatial_parameters);
	//XMFLOAT3 texturespace_origin();
	//XMFLOAT3 texturespace_dimensions();

private:

	void ConfigureTransforms(RegularGridSpatialParameters rg_spatial_parameters);

	void Define_Texturespace_to_Modelspace_Transform(RegularGridSpatialParameters rg_spatial_parameters);
	void Define_Modelspace_to_Texturespace_Transform();

	//void Define_Voxelspace_to_Texturespace_Transform();
	//XMMATRIX Voxelspace_to_Texturespace_Transform = XMMatrixIdentity();

	//void Define_Voxelspace_to_Modelspace_Transform();
	//XMMATRIX Voxelspace_to_Modelspace_Transform = XMMatrixIdentity();
	static XMMATRIX CreateLinearTransform(XMFLOAT3 from_origin, XMFLOAT3 to_origin,
		XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions,
		XMFLOAT3 from_to_to_normals[3]);
	
public:
	XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector);
	XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector);
	XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector);
};