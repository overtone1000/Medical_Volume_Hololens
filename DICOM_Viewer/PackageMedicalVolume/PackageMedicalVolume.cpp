// PackageMedicalVolume.cpp : Defines the entry point for the console application.
//

#include "Medical_Volume_Packager.h"


//"C:\Users\Tyler\Downloads\angle_needle_fbfout (txt).csv"
//"C:\Users\Tyler\Desktop\@LeahCT\844225\844227"

//#define SYNTHETIC //define this to convert a synthetic test file from yor labs
//undefined, it converts the directory

int main(int argc, char* argv[])
{
	
	//argv[0] is always the program name
	//argv[1] should be the directory containing the DICOM files
	
	if (argc < 2)
	{
		cout << "Incorrect usage. An argument is expected." << endl;
		cout << "Please supply the directory containing DICOM files." << endl;
		return EXIT_FAILURE;
	}
	if (argc > 2)
	{
		cout << "Incorrect usage. Only one argument is expected." << endl;
		cout << "Please supply only the directory containing DICOM files." << endl;
		return EXIT_FAILURE;
	}

	string directory = string(argv[1]);

	Data_3D<float> vd;
	
	int conv_result=EXIT_SUCCESS;
#ifdef SYNTHETIC
	Convert_SyntheticData_to_Medical_Volume(directory, &vd);
#else
	Convert_to_Medical_Volume(directory, &vd);
#endif
	
	if (conv_result != EXIT_SUCCESS)
	{
		return conv_result;
	}



	//Build_kdtree(directory, &vd);

	//Build_minmaxtree(directory, &vd);

	return EXIT_SUCCESS;
}