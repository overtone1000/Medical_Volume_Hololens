// CreateMarchingCubesDictionary.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "Common\TRM.h"

#include <string>
#include "Graphics\Marching_Cubes\MarchingCubeDictionary.h"


int main(int argc, char* argv[])
{
	using namespace std;

	//argv[0] is always the program name
	//argv[1] should be the directory containing where the file will be saved

	if (argc < 2)
	{
		cout << "Incorrect usage. An argument is expected." << endl;
		cout << "Please supply the directory where the file should be saved." << endl;
		return EXIT_FAILURE;
	}
	if (argc > 2)
	{
		cout << "Incorrect usage. Only one argument is expected." << endl;
		cout << "Please supply only the directory where the file should be saved." << endl;
		return EXIT_FAILURE;
	}

	string directory = string(argv[1]);
	string filename = directory + "\\mcdictionary.dat";
	MarchingCubeDictionary::Build();
	if (MarchingCubeDictionary::Save(filename))
	{
		TRM::Output::console("Saved as " + filename);
	}
	else
	{
		TRM::Output::console("Dictionary save failed.");
	}

	MarchingCubeDictionary::Load(filename);

	return 0;
}

