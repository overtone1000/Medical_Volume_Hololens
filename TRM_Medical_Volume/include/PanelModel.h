#pragma once

#include "SpatialModel.h"

class Panel : public SpatialModel
{

public:
	Panel();
	~Panel();

	struct PanelSpatialParameters
	{
		XMFLOAT2 modelspace_dimensions;
		unsigned int model_pixelcounts[2];
	};

	//These mandatory functions MUST be called from the child class for spatialmodel functionality
	void InitializeSpatialModel(ID3D11Device* device, PanelSpatialParameters params); //call this in the child's initialization function

private:

	void ConfigureTransforms(PanelSpatialParameters params);

	void Define_Texturespace_to_Modelspace_Transform(PanelSpatialParameters params);
	void Define_Modelspace_to_Texturespace_Transform();

public:
	XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector);
	XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector);
	XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector);
};