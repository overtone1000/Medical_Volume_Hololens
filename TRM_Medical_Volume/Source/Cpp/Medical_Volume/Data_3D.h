#pragma once
#include <fstream>
#include "Data_2D.h"
#include <DirectXMath.h>
#include "..\Graphics\Spatial\SpatialConfiguration.h" //"SpatialConfiguration.h"


namespace Data_3D_Reference
{
	struct Indices3D
	{
		unsigned int indices[3];
		unsigned int x() { return indices[0]; }
		unsigned int y() { return indices[1]; }
		unsigned int z() { return indices[2]; }
	};

	template<typename T_pixel_vc>
	struct VoxelCube
	{
		T_pixel_vc corners[8];
		T_pixel_vc maximum()
		{
			T_pixel_vc retval = corners[0];
			for (int n = 1; n < 8; n++)
			{
				if (corners[n] > retval) {
					retval = corners[n];
				}
			}
			return retval;
		}
		T_pixel_vc minimum()
		{
			T_pixel_vc retval = corners[0];
			for (int n = 1; n < 8; n++)
			{
				if (corners[n] < retval) {
					retval = corners[n];
				}
			}
			return retval;
		}
		VoxelCube<T_pixel_vc>& operator = (const VoxelCube<T_pixel_vc>& other)
		{
			if (this != &other)
			{
				for (int n = 0; n < 8; n++)
				{
					corners[n] = other.corners[n];
				}
			}
			return *this;
		}
	};
}

using namespace DirectX;
using namespace Data_3D_Reference;

template<typename T_pixel> class Data_3D :
	public Data_2D<T_pixel>
{
public:
	Data_3D();
	~Data_3D();
	
	unsigned int depth;

	unsigned int voxels();

	//Leave these in for now event though they should be made obsolete by RegularGridConfiguration structure
	//XMFLOAT3 depth_direction;
	XMFLOAT3 voxelcounts();
	//XMFLOAT3 voxeldimensions;

private: //These are visible from Data_2D as necessary, but shouldn't be visible from Data_3D; for now, just declare them here as private. Later, change the inheritance to make it cleaner. Data_3D shouldn't inherit these things.
	XMFLOAT3 column_direction;
	XMFLOAT3 row_direction;
	XMFLOAT2 voxeldimensions;

public:	
	bool save_asfile(std::string file_path);
	bool load_fromfile(std::string file_path);

private:
	SpatialConfiguration* spatial_configuration=nullptr;

public:
	void SetSpatialConfiguration(SpatialConfiguration* spat_config) {
		SpatialConfiguration* old_config = spatial_configuration;
		this->spatial_configuration = spat_config;
		if (old_config)
		{
			delete old_config;
			old_config = nullptr;
		}
	}
	SpatialConfiguration* GetSpatialConfiguration() {
		return spatial_configuration;
	}

	void DefinePitches(); //This is only called when a volume is loaded from a file, which is sub-optimal, but need to make it available for testing

	Indices3D VoxelIndex1D_to_Indices3D(unsigned int Voxel_i);
	unsigned int Indices3D_to_VoxelIndex1D(Indices3D i3D);

	Indices3D CubeIndex1D_to_Indices3D(unsigned int Cube_i);
	unsigned int Indices3D_to_CubeIndex1D(Indices3D i3D);

	unsigned int CubeIndex_to_VoxelIndex(unsigned int VoxelIndex);
	VoxelCube<T_pixel> GetCube(Indices3D i3D);
	VoxelCube<T_pixel> GetCube(unsigned int Cube_i);

	unsigned int CubeStudyPitch();
	unsigned int VoxelStudyPitch();

private:

	unsigned int cuberowpitch;
	unsigned int cubeslicepitch;
	unsigned int cubeseriespitch;

	unsigned int voxelrowpitch;
	unsigned int voxelslicepitch;
	unsigned int voxelseriespitch;
};

template<typename T_pixel>
Data_3D<T_pixel>::Data_3D()
{
}

template<typename T_pixel>
Data_3D<T_pixel>::~Data_3D()
{
}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::voxels()
{
	return width*height*depth;
}

template<typename T_pixel>
inline XMFLOAT3 Data_3D<T_pixel>::voxelcounts()
{
	XMFLOAT3 retval;
	retval.x = (float)width;
	retval.y = (float)height;
	retval.z = (float)depth;
	return retval;
}

template<typename T_pixel>
inline bool Data_3D<T_pixel>::save_asfile(std::string file_path)
{
	ofstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(file_path.c_str()))
	{
		std::remove(file_path.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(file_path, ios::binary);

	//Every file will have a width, height, and depth
	file.write((char*)&width, sizeof(width));
	file.write((char*)&height, sizeof(height));
	file.write((char*)&depth, sizeof(depth));	

	//Next is the configuration type
	SpatialConfiguration::ModelTypes model_type = spatial_configuration->GetType();
	file.write((char*)&model_type, sizeof(model_type));

	//Next in the file is the configuration data
	spatial_configuration->ToFile(&file);

	//Then, after spatial data, every file contains the scalar field data
	DefinePitches(); //Have to do this so voxelseriespitch is correct
	int bytecount = voxelseriespitch * sizeof(T_pixel);
	file.write((char*)(data), bytecount);

	//Close when finished
	file.close();

	return true;
}

template<typename T_pixel>
inline bool Data_3D<T_pixel>::load_fromfile(std::string file_path)
{
	std::ifstream file;

	//Delete the file if it exists
	if (!TRM::FileSystem::fileexists(file_path.c_str()))
	{
		TRM::Output::debug("File not found or cannot be accessed.");
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(file_path, std::ios::binary);

	//Every file will have a width, height, and depth
	file.read((char*)&width, sizeof(width));
	file.read((char*)&height, sizeof(height));
	file.read((char*)&depth, sizeof(depth));

	//Next is the configuration type
	SpatialConfiguration::ModelTypes model_type;
	file.read((char*)&model_type, sizeof(model_type));

	//Next is the configuration data
	switch (model_type)
	{
	case SpatialConfiguration::ModelTypes::RegularGrid:
	{
		RegularGridConfiguration* config = new RegularGridConfiguration();
		config->FromFile(&file);
		SetSpatialConfiguration(config);
		break;
	}
	case SpatialConfiguration::ModelTypes::SectionedPyramid:
	{
		SectionedPyramidConfiguration* config = new SectionedPyramidConfiguration();
		config->FromFile(&file);
		SetSpatialConfiguration(config);
		break;
	}
	default:
	{
		TRM::Output::debug("Unrecoginzed type.");
		return false;
	}
	}

	if (data != nullptr)
	{
		delete[] data;
		data = nullptr;
	}

	//Finally, every file has the data
	DefinePitches();
	int bytecount = voxelseriespitch * sizeof(T_pixel);
	data = (T_pixel*)new char[bytecount];
	file.read((char*)(data), bytecount);

	//Close when finished
	file.close();

	TRM::Output::debug("File " + file_path + " loaded as Data_3D with " + TRM::Strings::tostring(voxelseriespitch) + " voxels.");

	return true;
}

template<typename T_pixel>
inline Indices3D Data_3D<T_pixel>::VoxelIndex1D_to_Indices3D(unsigned int Voxel_i)
{
	Indices3D voxelindices;
	std::ldiv_t divres = std::div((long)Voxel_i, (long)voxelslicepitch);
	voxelindices.indices[2] = (unsigned int)divres.quot;
	divres = std::div((long)divres.rem, (long)voxelrowpitch);
	voxelindices.indices[1] = (unsigned int)divres.quot;
	voxelindices.indices[0] = (unsigned int)divres.rem;
	return voxelindices;
}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::Indices3D_to_VoxelIndex1D(Indices3D i3D)
{
	return i3D.indices[2] * voxelslicepitch + i3D.indices[1] * voxelrowpitch + i3D.indices[0];
}

template<typename T_pixel>
inline Indices3D Data_3D<T_pixel>::CubeIndex1D_to_Indices3D(unsigned int Cube_i)
{
	Indices3D cubeindices;
	std::ldiv_t divres = std::div((long)Cube_i, (long)cubeslicepitch);
	cubeindices.indices[2] = (unsigned int)divres.quot;
	divres = std::div((long)divres.rem, (long)cuberowpitch);
	cubeindices.indices[1] = (unsigned int)divres.quot;
	cubeindices.indices[0] = (unsigned int)divres.rem;
	return cubeindices;
}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::Indices3D_to_CubeIndex1D(Indices3D i3D)
{
	return i3D.indices[2] * cubeslicepitch + i3D.indices[1] * cuberowpitch + i3D.indices[0];
}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::CubeIndex_to_VoxelIndex(unsigned int CubeIndex)
{
	Indices3D i3D = CubeIndex1D_to_Indices3D(CubeIndex);
	return Indices3D_to_VoxelIndex1D(i3D);
}

template<typename T_pixel>
inline VoxelCube<T_pixel> Data_3D<T_pixel>::GetCube(Indices3D i3D)
{
	unsigned int VoxelIndex = Indices3D_to_VoxelIndex1D(i3D);

	VoxelCube<T_pixel> retval;
	retval.corners[0] = data[VoxelIndex];
	retval.corners[1] = data[VoxelIndex + 1];
	retval.corners[2] = data[VoxelIndex + voxelrowpitch];
	retval.corners[3] = data[VoxelIndex + voxelrowpitch + 1];
	retval.corners[4] = data[VoxelIndex + voxelslicepitch];
	retval.corners[5] = data[VoxelIndex + voxelslicepitch + 1];
	retval.corners[6] = data[VoxelIndex + voxelslicepitch + voxelrowpitch];
	retval.corners[7] = data[VoxelIndex + voxelslicepitch + voxelrowpitch + 1];
	return retval;
}

template<typename T_pixel>
inline VoxelCube<T_pixel> Data_3D<T_pixel>::GetCube(unsigned int Cube_i)
{

	Indices3D i3D = CubeIndex1D_to_Indices3D(Cube_i);
	return GetCube(i3D);

}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::CubeStudyPitch()
{
	return cubeseriespitch;
}

template<typename T_pixel>
inline unsigned int Data_3D<T_pixel>::VoxelStudyPitch()
{
	return voxelseriespitch;
}

template<typename T_pixel>
inline void Data_3D<T_pixel>::DefinePitches()
{
	cuberowpitch = width - 1;
	cubeslicepitch = cuberowpitch * (height - 1);
	cubeseriespitch = cubeslicepitch * (depth - 1);

	voxelrowpitch = width;
	voxelslicepitch = voxelrowpitch * height;
	voxelseriespitch = voxelslicepitch * depth;
}
