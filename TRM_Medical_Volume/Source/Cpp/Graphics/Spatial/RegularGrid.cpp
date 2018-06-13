#include "pch.h"
#include "RegularGrid.h"

RegularGrid::RegularGrid()
{
	SpatialModel::InitializeTexurespaceParameters();
}

RegularGrid::~RegularGrid()
{
	SpatialModel::ReleaseResources();
}

void RegularGrid::InitializeSpatialModel(ID3D11Device * device, RegularGridSpatialParameters spatial_parameters)
{
	//Store spatial_parameters that are needed for transform configuration
	modelspace_parameters.right_handed = spatial_parameters.modelspace_is_righthanded;
	modelspace_parameters.origin = { spatial_parameters.model_origin.x, spatial_parameters.model_origin.y, spatial_parameters.model_origin.z, 1.0 };
	modelspace_parameters.plane_corner_indices.clear();
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Front1);
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Back1);
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Left1);
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Right1);
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Top1);
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Bottom1);

	//Create transform matrices
	ConfigureTransforms(spatial_parameters); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

	//Set the modelspace parameters that need to be calculated
	//modelspace_parameters.center = XMVector4Transform(texturespace_parameters.center, stransforms_for_DXfunctions.textureToModelspace);
	for (int n = 0; n < 8; n++)
	{
		modelspace_parameters.corners[n] = XMVector4Transform(texturespace_parameters.corners[n], stransforms_for_DXfunctions.textureToModelspace);
	}

	//Run the anchor class initialization
	SpatialModel::ModelParameters m_params;
	m_params.type = SpatialConfiguration::ModelTypes::RegularGrid;
	memcpy(m_params.voxelcounts, spatial_parameters.model_voxelcounts, sizeof(m_params.voxelcounts));
	SpatialModel::InitializeSpatialModel(device, m_params); //After the transforms have been initialize, run the anchor function
}

XMFLOAT3 RegularGrid::modelspace_dimensions(RegularGridSpatialParameters rg_spatial_parameters)
{
	XMFLOAT3 retval;
	retval.x = rg_spatial_parameters.model_voxelcounts[0] * rg_spatial_parameters.model_voxeldimensions.x;
	retval.y = rg_spatial_parameters.model_voxelcounts[1] * rg_spatial_parameters.model_voxeldimensions.y;
	retval.z = rg_spatial_parameters.model_voxelcounts[2] * rg_spatial_parameters.model_voxeldimensions.z;
	return retval;
}

void RegularGrid::ConfigureTransforms(RegularGridSpatialParameters rg_spatial_parameters)
{
	TRM::Output::debug("Defining texturespace to modelspace");
	Define_Texturespace_to_Modelspace_Transform(rg_spatial_parameters);
	TRM::Output::debug("Defining modelspace to texturespace");
	Define_Modelspace_to_Texturespace_Transform(); //has to be defined after Texturespace_to_Modelspace (dependent)
	//TRM::Output::debug("Defining voxelspace to texturespace");
	//Define_Voxelspace_to_Texturespace_Transform();
	//TRM::Output::debug("Defining voxelspace to modelspace");
	//Define_Voxelspace_to_Modelspace_Transform(); //has to be defined after Voxelspace_to_Texturespace (dependent)
	TRM::Output::debug("Defining modelspace center");
}

void RegularGrid::Define_Modelspace_to_Texturespace_Transform()
{
	//Remember that these functions can't use anything in modelspace_parameters, because they haven't been defined yet. The results of these function allow for calculation of modelspace parameters.

	stransforms_for_DXfunctions.modelToTexturespace = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace);
	stransforms_for_DXfunctions.modelToTexturespace_normal = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace_normal);
}

void RegularGrid::Define_Texturespace_to_Modelspace_Transform(RegularGridSpatialParameters rg_spatial_parameters)
{
	XMFLOAT3 from_to_to_normals[3];
	from_to_to_normals[0] = TRM::DXMathHelper::xmfloat3_norm(rg_spatial_parameters.model_directions[0]);
	from_to_to_normals[1] = TRM::DXMathHelper::xmfloat3_norm(rg_spatial_parameters.model_directions[1]);
	from_to_to_normals[2] = TRM::DXMathHelper::xmfloat3_norm(rg_spatial_parameters.model_directions[2]);

	if (Texturespace_Modelspace_Handedness_IsOpposite())
	{
		from_to_to_normals[2].x = -from_to_to_normals[2].x;
		from_to_to_normals[2].y = -from_to_to_normals[2].y;
		from_to_to_normals[2].z = -from_to_to_normals[2].z;
	}

	XMFLOAT3 realspace_orig = TRM::DXMathHelper::xmfloat3_component_multiply(rg_spatial_parameters.model_origin, rg_spatial_parameters.scale_ratio);
	XMFLOAT3 realspace_dim = TRM::DXMathHelper::xmfloat3_component_multiply(modelspace_dimensions(rg_spatial_parameters), rg_spatial_parameters.scale_ratio);

	stransforms_for_DXfunctions.textureToModelspace = CreateLinearTransform(
		XMFLOAT3(texturespace_origin.x, texturespace_origin.y, texturespace_origin.z),
		realspace_orig,
		texturespace_dimensions,
		realspace_dim,
		from_to_to_normals);

	stransforms_for_DXfunctions.textureToModelspace_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace));
}

/*
void RegularGrid::Define_Voxelspace_to_Texturespace_Transform()
{
	//Transforms from the top left corner of the voxel (based on index) to texture space

	XMFLOAT3 from_to_to_normals[3];
	from_to_to_normals[0] = XMFLOAT3(1, 0, 0);
	from_to_to_normals[1] = XMFLOAT3(0, 1, 0);
	from_to_to_normals[2] = XMFLOAT3(0, 0, 1);

	XMFLOAT3 voxelspace_orig = XMFLOAT3(0, 0, 0);
	XMFLOAT3 texturespace_orig = XMFLOAT3(0, 0, 0);

	XMFLOAT3 voxelspace_dimensions = XMFLOAT3(this->spatial_parameters.model_voxelcounts[0] + 1, this->spatial_parameters.model_voxelcounts[1] + 1, this->spatial_parameters.model_voxelcounts[2] + 1); //To map all the way to 1 in texturespace, just count one more voxel in each direction
	XMFLOAT3 texturespace_dimensions = XMFLOAT3(1, 1, 1);

	Voxelspace_to_Texturespace_Transform = CreateTransform(
		voxelspace_orig, texturespace_orig, voxelspace_dimensions, texturespace_dimensions,
		from_to_to_normals);
}

void RegularGrid::Define_Voxelspace_to_Modelspace_Transform()
{
	//This throws an exception. Not sure why.
	//Voxelspace_to_Modelspace_Transform = DirectX::XMMatrixMultiply(Voxelspace_to_Texturespace_Transform, Texturespace_to_Modelspace_Transform); //no idea why this was throwing exceptions
}

*/



XMFLOAT3 RegularGrid::Modelspace_to_Texturespace(XMFLOAT3 realspace_vector)
{
	return TRM::DXMathHelper::Transform(realspace_vector, &stransforms_for_DXfunctions.modelToTexturespace);
}

XMFLOAT3 RegularGrid::Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector)
{
	return TRM::DXMathHelper::Transform(texturespace_vector, &stransforms_for_DXfunctions.textureToModelspace);
}

XMFLOAT3 RegularGrid::Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector)
{
	TRM::Output::debug("Transform parameters for Voxelspace_to_Modelspace is defined but not checked.");
	XMFLOAT3 texturespace_vector = Voxelspace_to_Texturespace(voxelspace_vector);
	return Texturespace_to_Modelspace(texturespace_vector);
}