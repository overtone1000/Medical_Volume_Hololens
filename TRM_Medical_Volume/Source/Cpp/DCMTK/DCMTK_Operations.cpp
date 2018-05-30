#include "DCMTK_Operations.h"

using namespace DirectX;

bool DCMTK_Operations::getimagedata_DCMTK(string dicom_path, Data_2D<float>* imagedata)
{
	long start = TRM_utils::millis();

	if (!TRM_utils::fileexists(dicom_path.c_str()))
	{
		TRM_utils::debug("Error: file does not exist or is inaccessible");
		return false;
	}
	
	DcmFileFormat fileformat;
	DcmInputFileStream fileStream(dicom_path.c_str());
	OFCondition status = fileStream.status();
	if (status.good())
	{
		/* first, read meta-header */
		fileformat.setReadMode(E_FileReadMode::ERM_autoDetect);
		fileformat.transferInit();
		status = fileformat.read(fileStream);
		if (status.good())
		{
			OFString sopClassUID, xferUID;
			if (fileformat.getMetaInfo()->findAndGetOFString(DCM_MediaStorageSOPClassUID, sopClassUID).good())
				TRM_utils::debug("SOP Class UID: ");
				TRM_utils::debug(sopClassUID.c_str());
			if (fileformat.getMetaInfo()->findAndGetOFString(DCM_TransferSyntaxUID, xferUID).good())
				TRM_utils::debug("Transfer Syntax UID: ");
				TRM_utils::debug(xferUID.c_str());
			/* then read dataset if certain criteria are met */
			
			OFString imageorientation;
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_ImageOrientationPatient, imageorientation).good())
			{
				float* orientation = processtabdelimitedstring(imageorientation);
				imagedata->column_direction.x = orientation[0];
				imagedata->column_direction.y = orientation[1];
				imagedata->column_direction.z = orientation[2];
				imagedata->row_direction.x = orientation[3];
				imagedata->row_direction.y = orientation[4];
				imagedata->row_direction.z = orientation[5];
				delete orientation;
			}

			OFString sliceposition;
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_ImagePositionPatient, sliceposition).good())
			{
				float* position = processtabdelimitedstring(sliceposition);
				imagedata->position.x = position[0];
				imagedata->position.y = position[1];
				imagedata->position.z = position[2];
				delete position;
			}

			OFString voxeldimensions;
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_PixelSpacing, voxeldimensions).good())
			{
				float* pixdim = processtabdelimitedstring(voxeldimensions);
				//Load 1 first, because Y spacing is presented first
				imagedata->voxeldimensions.y = pixdim[0];
				imagedata->voxeldimensions.x = pixdim[1];
				delete pixdim;
			}

			//Rescaling isn't necessary. getInterData takes care of it.
			/*
			OFString rescale_slope;
			if (fileformat.getDataset()->findAndGetOFString(DCM_RescaleSlope, rescale_slope).good())
			{
				float* rescaleslope = processtabdelimitedstring(rescale_slope);
				imagedata->rescaleSlope = rescaleslope[0];
			}

			OFString rescale_intercept;
			if (fileformat.getDataset()->findAndGetOFString(DCM_RescaleIntercept, rescale_intercept).good())
			{
				float* rescaleintercept = processtabdelimitedstring(rescale_intercept);
				imagedata->rescaleIntercept = rescaleintercept[0];
			}
			*/
		}
		fileformat.transferEnd();
	}

	DicomImage *image = new DicomImage(dicom_path.c_str());
	
	if (image == NULL)
	{
		TRM_utils::debug("Error: cannot load DICOM image");
		return false;
	}
	if (image->getStatus() != EIS_Normal)
	{
		TRM_utils::debug("Error: DICOM image status is abnormal");
		return false;
	}
	if (!image->isMonochrome())
	{
		TRM_utils::debug("Error: Expected monochrome image");
		return false;
	}

	imagedata->width = (uint)image->getWidth();
	imagedata->height = (uint)image->getHeight();

	//Get the data out of the image
	TRM_utils::debug("Getting data from image");
	const DiPixel* dp = image->getInterData();
	//image->getOutputData();

	if (imagedata->pixelcount() != dp->getCount())
	{
		TRM_utils::debug("Pixel count error.");
		return false;
	}
	EP_Representation rep = dp->getRepresentation();
	const void* cpixeldata = dp->getData();

	if (cpixeldata == NULL)
	{
		TRM_utils::debug("Error: Output data failed");
		return false;
	}

	switch (rep)
	{
	case EP_Representation::EPR_Sint8:
		imagedata->copy_pixeldata<INT8>(cpixeldata, imagedata->pixelcount());
		break;
	case EP_Representation::EPR_Sint16:
		imagedata->copy_pixeldata<INT16>(cpixeldata, imagedata->pixelcount());
		break;
	case EP_Representation::EPR_Sint32:
		imagedata->copy_pixeldata<INT32>(cpixeldata, imagedata->pixelcount());
		break;
	case EP_Representation::EPR_Uint8:
		imagedata->copy_pixeldata<UINT8>(cpixeldata, imagedata->pixelcount());
		break;
	case EP_Representation::EPR_Uint16:
		imagedata->copy_pixeldata<UINT16>(cpixeldata, imagedata->pixelcount());
		break;
	case EP_Representation::EPR_Uint32:
		imagedata->copy_pixeldata<UINT32>(cpixeldata, imagedata->pixelcount());
		break;
	default:
		TRM_utils::debug("Unanticipated EP_Representation = " + TRM_utils::tostring(rep));
		break;
	}

	delete image;

	//Rescaling isn't necessary! This is done automatically by the getInterData() function!
	/*
	if (imagedata->rescaleSlope != 1.0f || imagedata->rescaleIntercept != 0.0f)
	{
		TRM_utils::debug("Rescale slope = " + TRM_utils::tostring(imagedata->rescaleSlope) +
			", Rescale intercept = " + TRM_utils::tostring(imagedata->rescaleIntercept));
		for (int n = 0; n < imagedata->pixelcount(); n++)
		{
			imagedata->data[n] = imagedata->data[n] * imagedata->rescaleSlope + imagedata->rescaleIntercept;
		}
	}
	else
	{
		TRM_utils::debug("No rescale required.");
	}
	*/

	long stop = TRM_utils::millis();
	TRM_utils::debug("Milliseconds required to read image = " + TRM_utils::tostring(stop - start));
	
	return true;
}

bool DCMTK_Operations::getvolumedata_DCMTK(string dicom_path, Data_2D<float>* imagedata)
{
	//vector<string> files = TRM_utils::files_in_directory(dicom_path);
	return false;
}

DCMTK_3DFileData DCMTK_Operations::getdata_DCMTK(string dicom_path)
{
	DCMTK_3DFileData retval;
	retval.validdicom = false;
	retval.filename = dicom_path;

	if (!TRM_utils::fileexists(dicom_path.c_str()))
	{
		TRM_utils::debug("Error: file does not exist or is inaccessible");
		return retval;
	}

	ifstream file;
	//Open in binary mode (no character type processing such as newline)
	file.open(dicom_path.c_str(),ios::binary);
	char magicword[] = "DICM";
	char readword[] = "0000";
	file.seekg(128);
	file.read((char*)&readword, 4);
	if (strcmp(magicword,readword)!=0)
	{
		TRM_utils::debug("Error: file does not have DICOM magic word.");
		return retval;
	}

	DcmFileFormat fileformat;
	DcmInputFileStream fileStream(dicom_path.c_str());
	OFCondition status = fileStream.status();
	if (status.good())
	{
		/* first, read meta-header */
		fileformat.setReadMode(E_FileReadMode::ERM_autoDetect);
		
		fileformat.transferInit();
		status = fileformat.read(fileStream);
		if (status.good())
		{
			OFString result;
			if (fileformat.getDataset()->findAndGetOFString(DCM_StudyInstanceUID, result).good())
			{
				retval.StudyUID = std::string(result.c_str());
			}
			if (fileformat.getDataset()->findAndGetOFString(DCM_SeriesInstanceUID, result).good())
			{
				retval.SeriesUID = std::string(result.c_str());
			}
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_ImageOrientationPatient, result).good())
			{
				retval.Orientation = std::string(result.c_str());
			}
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_PixelSpacing, result).good())
			{
				retval.PixelSpacing = std::string(result.c_str());
			}
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_ImagePositionPatient, result).good())
			{
				float* vals = DCMTK_Operations::processtabdelimitedstring(result);
				XMFLOAT3 posabs(vals);
				retval.set_position_abs(posabs);
				delete vals;
			}
			if (fileformat.getDataset()->findAndGetOFStringArray(DCM_PatientPosition, result).good())
			{
				/*
				HFP
				HFS
				HFDR
				HFDL
				FFP
				FFS
				FFDR
				FFDL
				HF=head first
				FF=feet first
				P=prone
				S=supine
				DR=decub right
				DL=decub left
				*/
				retval.PatientPosition = std::string(result.c_str());
			}
		}
		fileformat.transferEnd();
		retval.validdicom = true;
	}
	return retval;
}

float* DCMTK_Operations::processtabdelimitedstring(OFString input)
{
	int numberofvalues = 1;
	for (uint n = 0; n < input.length(); n++)
	{
		if (input[n] == '\\') { 
			numberofvalues++; 
		}
	}
	float* retval = new float[numberofvalues];
	int start = 0;
	int currentvalue = 0;
	for (uint n = 0; n < input.length(); n++)
	{
		if (input[n] == '\\' || n==input.length() -1)
		{		
			if (n == input.length() - 1) { n++; } //If n isn't pointing to a slash, need to compensate to read the last character
			size_t size = n - start;
			string tempstr = input.substr(start, size).c_str();
			retval[currentvalue] = stof(tempstr,&(size));

			currentvalue++;
			start = n + 1;
		}
	}
	return retval;
}

/*
float DCMTK_Operations::vector_magnitude(float* vector, int dimensions)
{
	float d=0.0;
	for (int n = 0; n < dimensions; n++)
	{
		d += pow(vector[n], 2);
	}
	d = pow(d, 0.5);
	return (float)d;
}
*/