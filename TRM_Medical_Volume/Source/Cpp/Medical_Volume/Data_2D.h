#pragma once

#include <string>
#include <DirectXMath.h>

using namespace DirectX;

template<typename T_pixel> class Data_2D
{
public:
	Data_2D();
	~Data_2D();
	unsigned int width;
	unsigned int height;
	//unsigned int depth;  //This will only come into play with the Data_3D object

	//Rescaling isn't necessary, done by DCMTK library
	//float rescaleIntercept = 0;
	//float rescaleSlope = 1;
	
	XMFLOAT3 position;
	XMFLOAT3 column_direction;
	XMFLOAT3 row_direction;
	// float depth_direction[3]; //This will only come into play with the Data_3D object
	XMFLOAT2 voxeldimensions;

public:

	T_pixel* data;
	unsigned int pixelcount() { return width*height; }
	unsigned int pixelsize() { return sizeof(T_pixel); }
	unsigned int row_byte_pitch() { return width*pixelsize(); }
	unsigned int slice_byte_pitch() { return width*height*pixelsize(); }

	bool save_asfile(std::string file_path);
	bool load_fromfile(std::string file_path);
	
	void Release();
	template<typename T_source> void copy_pixeldata(const void* source, int sourcelength);

private:
	void initialize_to_null() 
	{
		width = 0;
		height = 0;
		
		position.x = 0;
		position.y = 0;
		position.z = 0;
		
		column_direction.x = 0;
		column_direction.y = 0;
		column_direction.z = 0;
		
		row_direction.x = 0;
		row_direction.y = 0;
		row_direction.z = 0;
		
		voxeldimensions.x = 0;
		voxeldimensions.y = 0;
		
		data = nullptr;
	}
};

template<typename T_pixel>
Data_2D<T_pixel>::Data_2D()
{
	initialize_to_null();
}

template<typename T_pixel>
Data_2D<T_pixel>::~Data_2D()
{
	Release();
	initialize_to_null();
}

template<typename T_pixel>
bool Data_2D<T_pixel>::save_asfile(std::string file_path)
{
	ofstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(file_path.c_str()))
	{
		std::remove(file_path.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(file_path, ios::binary);

	file.write((char*)&width, sizeof(width));
	file.write((char*)&height, sizeof(height));


	//This works fine with XMFLOAT3s
	file.write((char*)&position, sizeof(position));
	file.write((char*)&column_direction, sizeof(column_direction));
	file.write((char*)&row_direction, sizeof(row_direction));
	
	file.write((char*)&voxeldimensions, sizeof(voxeldimensions));

	file.write((char*)(data), slice_byte_pitch());

	//Close when finished
	file.close();

	return true;
}

template<typename T_pixel>
bool Data_2D<T_pixel>::load_fromfile(std::string file_path)
{
	ifstream file;

	//Delete the file if it exists
	if (!TRM::FileSystem::fileexists(file_path.c_str()))
	{
		TRM::Output::debug("File not found or cannot be accessed.");
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(file_path, ios::binary);

	file.read((char*)&width,sizeof(width));
	file.read((char*)&height, sizeof(height));
	
	//This works fine with XMFLOAT3s
	file.read((char*)&position, sizeof(position));
	file.read((char*)&column_direction, sizeof(column_direction));
	file.read((char*)&row_direction, sizeof(row_direction));
	
	file.read((char*)&voxeldimensions, sizeof(voxeldimensions));

	data = (T_pixel*)new char[slice_byte_pitch()];

	file.read((char*)(data), slice_byte_pitch());

	//Close when finished
	file.close();

	return true;
}

template<typename T_pixel>
template<typename T_source> void Data_2D<T_pixel>::copy_pixeldata(const void* source, int sourcelength)
{
	Release();
	long start = TRM::Time::millis();
	const T_source* cast_source = (const T_source*)source;
	data = new T_pixel[(sourcelength)];
	for (int n = 0; n < (sourcelength); n += 1)
	{
		data[n] = (T_pixel)(cast_source[n]);
		//TRM::Output::debug("In value = " + TRM::Strings::tostring(cast_source[n]) + ", " + "Out value = " + TRM::Strings::tostring(data[n]));
	}
	long stop = TRM::Time::millis();
	TRM::Output::debug("Milliseconds required to copy texture buffer from image buffer = " + TRM::Strings::tostring(stop - start));
	TRM::Output::debug("Buffer declared size = " + TRM::Strings::tostring(sourcelength));
	TRM::Output::debug("Sizeof buffer = " + TRM::Strings::tostring(sizeof(T_pixel)));
	//Cleanup of the returned array will need to happen in the calling function
}

template<typename T_pixel>
void Data_2D<T_pixel>::Release()
{ 
	if (data != nullptr) {
		delete data; 
		data = nullptr;
	}
}