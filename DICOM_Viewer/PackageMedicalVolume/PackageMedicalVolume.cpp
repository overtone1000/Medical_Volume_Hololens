// PackageMedicalVolume.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "TRM_utils.h"
#include "Data_2D.h"
#include "DCMTK_Operations.h"
#include "DCMTK_3DFileData.h"
#include "DXMathHelper.h"
#include "Data_3D.h"
#include "kdtree.h"

#include <string>
#include <vector>
#include <algorithm>

#include <DirectXMath.h>

using namespace DirectX;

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
	std::vector<std::string> files = TRM_utils::files_in_directory(directory + "\\*.*");

	std::vector<std::string> studyUIDs;
	std::vector<std::string> seriesUIDs;
	std::vector<std::string> orientations;
	std::vector<std::string> pixelspacings;
	
	cout << "Reading " << files.size() << " files from " << directory << endl;

	std::vector<DCMTK_3DFileData> validfiles;

	for (std::string & file : files) {
		DCMTK_3DFileData data = DCMTK_Operations::getdata_DCMTK(directory + "\\" + file);
		if (data.validdicom)
		{
			validfiles.push_back(data);
			if (!(TRM_utils::vector_contains_member(studyUIDs, data.StudyUID)))
			{
				studyUIDs.push_back(data.StudyUID);
			}
			if (!(TRM_utils::vector_contains_member(seriesUIDs, data.SeriesUID)))
			{
				seriesUIDs.push_back(data.SeriesUID);
			}
			if (!(TRM_utils::vector_contains_member(orientations, data.Orientation)))
			{
				orientations.push_back(data.Orientation);
			}if (!(TRM_utils::vector_contains_member(pixelspacings, data.PixelSpacing)))
			{
				pixelspacings.push_back(data.PixelSpacing);
			}
		}
	}

	if (validfiles.size() <= 0)
	{
		cout << "No valid files found.";
		return EXIT_FAILURE;
	}

	cout << validfiles.size() << " valid DICOM files were successfully read." << endl;

	if (studyUIDs.size() > 1)
	{
		cout << "Error." << endl;
		cout << studyUIDs.size() << " study UIDs detected: " << endl;
		for (std::string & studyUID : studyUIDs)
		{
			cout << studyUID << endl;
		}
		return EXIT_FAILURE;
	}

	if (seriesUIDs.size() > 1)
	{
		cout << "Error." << endl;
		cout << seriesUIDs.size() << " series UIDs detected: " << endl;
		for (std::string & seriesUID : seriesUIDs)
		{
			cout << seriesUID << endl;
		}
	}

	if (orientations.size() > 1)
	{
		cout << "Error." << endl;
		cout << orientations.size() << " orientations detected: " << endl;
		for (std::string & orientation : orientations)
		{
			cout << orientation << endl;
		}
	}

	if (pixelspacings.size() > 1)
	{
		cout << "Error." << endl;
		cout << pixelspacings.size() << " pixel spacings detected: " << endl;
		for (std::string & pixelspacing : pixelspacings)
		{
			cout << pixelspacing << endl;
		}
	}

/*At this step, it's confirmed that there is only 
one study,
only one series,
only one orientation,
only one pixel spacing
*/
	cout << "First check shows file set is valid." << endl;
	
	Data_3D<float> vd;

	Data_2D<float> id_temp;
	DCMTK_Operations::getimagedata_DCMTK(validfiles[0].filename, &id_temp);

	vd.column_direction = id_temp.column_direction;
	vd.row_direction = id_temp.row_direction;
	vd.height = id_temp.height;
	vd.width = id_temp.width;
	vd.depth = validfiles.size();
	vd.voxeldimensions.x = id_temp.voxeldimensions.x;
	vd.voxeldimensions.y = id_temp.voxeldimensions.y;
	
	//Use the cross product of the row and column cosines to approximate the expected direction of
	//slice displacement
	XMFLOAT3 expected_slice_direction;
	DXMathHelper::xmfloat3_cross(vd.column_direction, vd.row_direction, &expected_slice_direction);
	
	DCMTK_3DFileData* best_origin=nullptr;
	float best_origin_dot = FLT_MAX;
	float this_origin_dot;
	for (DCMTK_3DFileData & file : validfiles)
	{
		this_origin_dot = DXMathHelper::xmfloat3_dot(file.position_abs(), expected_slice_direction);
		if (this_origin_dot < best_origin_dot)
		{
			best_origin = &file;
			best_origin_dot = this_origin_dot;
		}
	}

	//Once origin is selected, set for each file
	for (DCMTK_3DFileData & file : validfiles)
	{
		//file.set_position_orig(validfiles[0].position_abs()); //This isn't the best way to pick the origin.
		file.set_position_orig((*best_origin).position_abs());
	}

	std::sort(validfiles.begin(), validfiles.end(), DCMTK_3DFileData::compare);
	XMFLOAT3 depth_direction=validfiles.back().depth_direction(); //use the furthest away slice to calculate depth_direction.
	float expected_dist_interval=0.0;
	float epsilon = 0.001;
	int dist_check = 0;
	int depth_direction_check = 0;

	float last_dist=0;
	
	//cout << "Interval \t Position \t\t\t Depth Cosines " << endl;

	for (DCMTK_3DFileData & file : validfiles)
	{
		//cout << this_dist-last_dist << "\t\t";
		//cout << dist[0] << ", " << dist[1] << ", " << dist[2] << "\t\t";
		if (&file == &validfiles[1]) {
			expected_dist_interval = file.distance() - last_dist;
			if (expected_dist_interval <= 0) { 
				//cout << "Interval Error"; 
				dist_check++;
			}
		}
		if (&file != &validfiles[0]) {
			//Only check cosines and distances after the first one

			//Check distance
			if (!DXMathHelper::float_equal(file.distance()-last_dist, expected_dist_interval, epsilon))
			{
				//cout << "Err";
				dist_check++;
			}

			//Check cosine
			//cout << cos[0] << ", " << cos[1] << ", " << cos[2] << "\t";
			if (!DXMathHelper::xmfloat3_equal(file.depth_direction(), depth_direction, epsilon))
			{
				//cout << "Err";
				depth_direction_check++;
			}
		}
		//cout << endl;
		last_dist = file.distance();
	}

	if (dist_check != 0) {
		cout << "Slice distance check failed for " << dist_check << " files.";
		return EXIT_FAILURE;
	}

	if(depth_direction_check!=0){ 
		cout << "depth_direction check failed for " << depth_direction_check << " files.";
		return EXIT_FAILURE; 
	}

	cout << "Second check shows file set is valid." << endl;
/*At this step, it's confirmed that
slices are equally spaced,
slices are displaced in the same direction (depth cosines are the same from slice to slice)
slices are ordered in increasing depth; this may not matter if it's consistent with the spatial mapping
*/

	//Depth of a voxel is calculated by getting the distance between the origin and the top left of the last slice
	//then dividing by the number of slices:
	vd.voxeldimensions.z = DXMathHelper::xmfloat3_length(validfiles.back().position_rel())/vd.depth;
	//Position is just set to the position of the first slice.
	DXMathHelper::xmfloat3_copy(&validfiles.front().position_abs(), &vd.position);

	//Copy the depth_direction to the Data_3D
	DXMathHelper::xmfloat3_copy(&depth_direction, &vd.depth_direction);

	//vd.data = new float[vd.seriespitch()];
	vd.data = new float[vd.width*vd.height*vd.depth];
	int currentslice = 0;
	//Need to load Data_2D, then import to Data_3D
	for (DCMTK_3DFileData file : validfiles) {
		Data_2D<float> id_temp2;
		if (DCMTK_Operations::getimagedata_DCMTK(file.filename, &id_temp2))
		{
			byte* dest = (byte*)(vd.data);
			dest+=currentslice*vd.slicepitch();
			memcpy(dest, id_temp2.data, vd.slicepitch());
			cout << "Copied file " << currentslice+1 << " of " << validfiles.size() << ", " << file.filename << endl;
			currentslice++;
		}
		else
		{
			cout << "Error reading image files." << endl;
			return EXIT_FAILURE;
		}
		//id_temp2.Release(); //This causes an access violation error on the end of this "for". Delete called twice?
		//cout << "Released temporary data." << endl;
	}

	std::string outfile = directory + "\\consolidated.vol";
	if (!vd.save_asfile(outfile))
	{
		cout << "Error saving volumetric file." << endl;
		return EXIT_FAILURE;
	}

	cout << "Result saved as " << outfile << endl;

	cout << "There are " << vd.VoxelStudyPitch() << " voxels in the study." << endl;
	for (int n = 0; n < vd.VoxelStudyPitch(); n++)
	{
		//cout << vd.data[n] << endl;
	}

	cout << endl;
		
	cout << "Writing kdtree to file." << endl;

	outfile = directory + "\\consolidated.kdt";

	kdtree kdt;
	kdt.WriteToFile(outfile,&vd);

	cout << "Result saved as " << outfile << endl;

	return EXIT_SUCCESS;
}