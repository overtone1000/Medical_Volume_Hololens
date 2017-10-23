#include "pch.h"
#include "SpatialConfiguration.h"

RegularGridConfiguration::~RegularGridConfiguration()
{
}

void RegularGridConfiguration::ToFile(std::ofstream * file)
{
	file->write((char*)&column_direction, sizeof(column_direction));
	file->write((char*)&row_direction, sizeof(row_direction));
	file->write((char*)&depth_direction, sizeof(depth_direction));
	file->write((char*)&voxeldimensions, sizeof(voxeldimensions));
}

void RegularGridConfiguration::FromFile(std::ifstream * file)
{
	file->read((char*)&column_direction, sizeof(column_direction));
	file->read((char*)&row_direction, sizeof(row_direction));
	file->read((char*)&depth_direction, sizeof(depth_direction));
	file->read((char*)&voxeldimensions, sizeof(voxeldimensions));
}

SectionedPyramidConfiguration::~SectionedPyramidConfiguration()
{
}

void SectionedPyramidConfiguration::ToFile(std::ofstream * file)
{
	file->write((char*)&height, sizeof(height));
	file->write((char*)&near_dimensions, sizeof(near_dimensions));
	file->write((char*)&far_dimensions, sizeof(far_dimensions));
}

void SectionedPyramidConfiguration::FromFile(std::ifstream * file)
{
	file->read((char*)&height, sizeof(height));
	file->read((char*)&near_dimensions, sizeof(near_dimensions));
	file->read((char*)&far_dimensions, sizeof(far_dimensions));
}
