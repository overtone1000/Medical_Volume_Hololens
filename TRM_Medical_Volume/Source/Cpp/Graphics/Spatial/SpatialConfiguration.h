#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include <vector>
#include <fstream>

using namespace DirectX;

class SpatialConfiguration
{
public:
	enum ModelTypes
	{
		RegularGrid,
		SectionedPyramid,
		Panel
	};
	virtual ~SpatialConfiguration() {};
	virtual ModelTypes GetType() = 0;
	virtual void ToFile(std::ofstream* file) = 0;
	virtual void FromFile(std::ifstream* file) = 0;
};

class RegularGridConfiguration : public SpatialConfiguration
{
public:
	XMFLOAT3 column_direction;
	XMFLOAT3 row_direction;
	XMFLOAT3 depth_direction;
	XMFLOAT3 voxeldimensions;
	~RegularGridConfiguration();
	SpatialConfiguration::ModelTypes GetType() { return SpatialConfiguration::ModelTypes::RegularGrid; }
	void ToFile(std::ofstream* file);
	void FromFile(std::ifstream* file);
};

class SectionedPyramidConfiguration : public SpatialConfiguration
{
public:
	float height; //voxel center to voxel center
	XMFLOAT2 near_dimensions; //voxel center to voxel center
	XMFLOAT2 far_dimensions; //voxel center to voxel center
	~SectionedPyramidConfiguration();
	SpatialConfiguration::ModelTypes GetType() { return SpatialConfiguration::ModelTypes::SectionedPyramid; }
	void ToFile(std::ofstream* file);
	void FromFile(std::ifstream* file);
};