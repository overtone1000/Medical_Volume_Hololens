#pragma once
#include "pch.h"
#include <string>
//#include "DirectXHelper.h" //not used and conflicts with the project file when this header is used in other projects
#include <fstream>
#include "..\Common\TRM_utils.h"
#include "..\Medical_Volume\Data_2D.h"

namespace TextureFileOperations
{
	bool checkread(std::string fileName_str);
	bool checkwrite(std::string fileName_str);
	std::string createfilename(Platform::String^ folder, std::string fileName_str);
	void readfromvector_it(void* dest, void* source, int size, int* index);

	template<typename T_pixel> Data_2D<T_pixel> ImageData_from_file(std::wstring filename)
	{
		Data_2D<T_pixel> retval;

		using namespace Windows::Storage;
		using namespace Concurrency;

		std::vector<byte> fileData;
		//fileData = PathIO::ReadBufferAsync(Platform::StringReference(filename.c_str()));
		
		//fileData.resize(fileData->Length);
		//Streams::DataReader::FromBuffer(fileData)->ReadBytes(Platform::ArrayReference<byte>(fileData.data(), fileData.size()));
			

		int index = 0;

		readfromvector_it(&retval.width, (void*)&(fileData[index]), sizeof(retval.width), &index);
		readfromvector_it(&retval.height, (void*)&(fileData[index]), sizeof(retval.height), &index);

		retval.data = (T_pixel*)new char[retval.slice_byte_pitch()];
		readfromvector_it(&retval.data, (void*)&(fileData[index]), sizeof(retval.slice_byte_pitch()), &index);
	
		return retval;
	}
}