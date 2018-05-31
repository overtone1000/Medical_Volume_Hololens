#pragma once

#include "../Medical_Volume/Medical_Texture2D.h" //<Medical_Texture2D.h>
#include "DCMTK_3DFileData.h"

//DCMTK includes
//#include <dcmtk/dcmimgle/dcmimage.h>
//#include <dcmtk/config/osconfig.h>
//#include <dcmtk/dcmdata/dctk.h>
//#include <dcmtk/dcmdata/dcistrmf.h>

//DirectX includes
#include <DirectXMath.h>

using namespace std;

namespace DCMTK_Operations
{
	using namespace DirectX;	

	bool getimagedata_DCMTK(string dicom_path, Data_2D<float>* imagedata);
	bool getvolumedata_DCMTK(string dicom_path, Data_2D<float>* imagedata);
	DCMTK_3DFileData getdata_DCMTK(string dicom_path);
	float* processtabdelimitedstring(OFString input);
	//float vector_magnitude(float* vector, int dimensions);
	//bool floats_equal(float val1, float val2, float epsilon);
	//bool vectors_equal(float* v1, float* v2, float epsilon, int dimensions);
};

