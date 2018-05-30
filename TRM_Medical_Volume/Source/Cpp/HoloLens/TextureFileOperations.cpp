#include "pch.h"
#include "TextureFileOperations.h"

namespace TextureFileOperations
{
	bool checkread(std::string fileName_str)
	{
		const char* fileName = fileName_str.c_str();
		TRM_utils::debug(fileName);
		std::ifstream in(fileName);
		bool retval = true;
		if (in.is_open())
		{
			TRM_utils::debug("Is open returned true.");
		}
		else
		{
			TRM_utils::debug("Is open returned false.");
			retval = false;
		}
		if (in)
		{
			TRM_utils::debug("In object is defined.");
			in.close();
		}
		else
		{
			TRM_utils::debug("In object is undefined."); 
			retval = false;
		}
		return retval;
	}
	bool checkwrite(std::string fileName_str)
	{
		const char* fileName = fileName_str.c_str();
		TRM_utils::debug(fileName);
		//write file
		bool retval = true;
		std::ofstream out(fileName, std::ios::out);
		if (out.is_open())
		{
			TRM_utils::debug("Is open returned true.");
		}
		else
		{
			TRM_utils::debug("Is open returned false.");
			retval = false;
		}
		if (out)
		{
			TRM_utils::debug("Out object is defined.");
			out << "haha";
			out.close();
		}
		else
		{
			TRM_utils::debug("Out object is undefined.");
			retval = false;
		}
		return retval;
	}
	std::string createfilename(Platform::String^ folder, std::string fileName_str)
	{
		//convert folder name from wchar to ascii
		std::wstring folderNameW(folder->Begin());
		std::string folderNameA(folderNameW.begin(), folderNameW.end());
		const char* charStr = folderNameA.c_str();
		return (folderNameA + "\\" + fileName_str);
	}

	void readfromvector_it(void* dest, void* source, int size, int* index)
	{
		memcpy(dest, source, size);
		*index += size;
	}
}