#include "pch.h"
#include "PanelModel.h"

Panel::Panel()
{
	SpatialModel::InitializeTexurespaceParameters();
}

Panel::~Panel()
{
	SpatialModel::ReleaseResources();
}

void Panel::InitializeSpatialModel(ID3D11Device * device, PanelSpatialParameters params)
{
	//Store spatial_parameters that are needed for transform configuration
	//modelspace_parameters.right_handed = spatial_parameters.modelspace_is_righthanded;
	//modelspace_parameters.origin = { spatial_parameters.model_origin.x, spatial_parameters.model_origin.y, spatial_parameters.model_origin.z, 1.0 };
	modelspace_parameters.plane_corner_indices.clear();
	modelspace_parameters.plane_corner_indices.push_back(cornerplanes.Front1);

	//Create transform matrices
	ConfigureTransforms(params); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

	//Set the modelspace parameters that need to be calculated
	//modelspace_parameters.center = XMVector4Transform(texturespace_parameters.center, stransforms_for_DXfunctions.textureToModelspace);
	for (int n = 0; n < 8; n++)
	{
		modelspace_parameters.corners[n] = XMVector4Transform(texturespace_parameters.corners[n], stransforms_for_DXfunctions.textureToModelspace);
	}

	//Run the anchor class initialization
	SpatialModel::ModelParameters m_params;
	m_params.type = SpatialConfiguration::ModelTypes::Panel;
	m_params.voxelcounts[0] = params.model_pixelcounts[0];
	m_params.voxelcounts[1] = params.model_pixelcounts[1];
	m_params.voxelcounts[2] = 1;
	SpatialModel::InitializeSpatialModel(device, m_params); //After the transforms have been initialize, run the anchor function
}

void Panel::ConfigureTransforms(PanelSpatialParameters params)
{
	TRM::Output::debug("Defining texturespace to modelspace");
	Define_Texturespace_to_Modelspace_Transform(params);
	TRM::Output::debug("Defining modelspace to texturespace");
	Define_Modelspace_to_Texturespace_Transform(); //has to be defined after Texturespace_to_Modelspace (dependent)
	//TRM::Output::debug("Defining voxelspace to texturespace");
	//Define_Voxelspace_to_Texturespace_Transform();
	//TRM::Output::debug("Defining voxelspace to modelspace");
	//Define_Voxelspace_to_Modelspace_Transform(); //has to be defined after Voxelspace_to_Texturespace (dependent)
	TRM::Output::debug("Defining modelspace center");
}

void Panel::Define_Modelspace_to_Texturespace_Transform()
{
	//Remember that these functions can't use anything in modelspace_parameters, because they haven't been defined yet. The results of these function allow for calculation of modelspace parameters.

	stransforms_for_DXfunctions.modelToTexturespace = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace);
	stransforms_for_DXfunctions.modelToTexturespace_normal = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace_normal);
}

void Panel::Define_Texturespace_to_Modelspace_Transform(PanelSpatialParameters params)
{
	XMFLOAT3 from_to_to_normals[3];
	from_to_to_normals[0] = XMFLOAT3(1, 0, 0);
	from_to_to_normals[1] = XMFLOAT3(0, 1, 0);
	from_to_to_normals[2] = XMFLOAT3(0, 0, 1);

	if (Texturespace_Modelspace_Handedness_IsOpposite())
	{
		from_to_to_normals[2].x = -from_to_to_normals[2].x;
		from_to_to_normals[2].y = -from_to_to_normals[2].y;
		from_to_to_normals[2].z = -from_to_to_normals[2].z;
	}

	XMFLOAT3 modelspace_orig = XMFLOAT3(0, 0, 0);
	XMFLOAT3 modelspace_dim = XMFLOAT3(params.modelspace_dimensions.x, params.modelspace_dimensions.y, FLT_MIN);

	stransforms_for_DXfunctions.textureToModelspace = CreateLinearTransform(
		XMFLOAT3(texturespace_origin.x, texturespace_origin.y, texturespace_origin.z),
		modelspace_orig,
		texturespace_dimensions,
		modelspace_dim,
		from_to_to_normals);

	stransforms_for_DXfunctions.textureToModelspace_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace));
}

/*
void Panel::Define_Voxelspace_to_Texturespace_Transform()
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

void Panel::Define_Voxelspace_to_Modelspace_Transform()
{
	//This throws an exception. Not sure why.
	//Voxelspace_to_Modelspace_Transform = DirectX::XMMatrixMultiply(Voxelspace_to_Texturespace_Transform, Texturespace_to_Modelspace_Transform); //no idea why this was throwing exceptions
}

*/


XMFLOAT3 Panel::Modelspace_to_Texturespace(XMFLOAT3 realspace_vector)
{
	return TRM::DXMathHelper::Transform(realspace_vector, &stransforms_for_DXfunctions.modelToTexturespace);
}

XMFLOAT3 Panel::Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector)
{
	return TRM::DXMathHelper::Transform(texturespace_vector, &stransforms_for_DXfunctions.textureToModelspace);
}

XMFLOAT3 Panel::Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector)
{
	TRM::Output::debug("Transform parameters for Voxelspace_to_Modelspace is defined but not checked.");
	XMFLOAT3 texturespace_vector = Voxelspace_to_Texturespace(voxelspace_vector);
	return Texturespace_to_Modelspace(texturespace_vector);
}