#pragma once

#include "..\..\Common\TRM_utils.h"
#include "Mfapi.h"

namespace MF_Functions
{
	//static bool convert_sample_format(IMFSample* p_input, GUID input_format, IMFSample* p_output, GUID output_format);
	bool sample_to_array_compressedgeneric(std::vector<unsigned char>* databuffer, IMFSample* pSample, int* size);
	bool sample_to_array_uncompressedgeneric(std::vector<unsigned char>* databuffer, IMFSample* pSample, GUID sample_format, int width, int height);
};