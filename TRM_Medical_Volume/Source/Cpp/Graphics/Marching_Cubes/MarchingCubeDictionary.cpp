
#include "MarchingCubeDictionary.h"

bool MarchingCubeDictionary::build_finished = false;
std::unordered_map<unsigned char, MarchingCube> MarchingCubeDictionary::dictionary_base;
std::unordered_map<unsigned int, MarchingCube> MarchingCubeDictionary::dictionary_full;
std::map<MarchingCubeCases::BaseCase, MarchingCube> MarchingCubeDictionary::basis_base;
std::vector<MarchingCube> MarchingCubeDictionary::basis_full;

MarchingCubeDictionary::MarchingCubeDictionary()
{
}

MarchingCubeDictionary::~MarchingCubeDictionary()
{
}

void MarchingCubeDictionary::Build()
{
	//std::thread t(MarchingCubeDictionary::Build_Background);
	Build_Background();
}

bool MarchingCubeDictionary::Save(std::string filename)
{
	try
	{
		std::ofstream file;

		//Delete the file if it exists
		if (TRM::FileSystem::fileexists(filename.c_str()))
		{
			std::remove(filename.c_str());
		}

		//Open in binary mode (no character type processing such as newline)
		file.open(filename, std::ios::binary);

		
		//Now write the dictionary, sizes first
		unsigned int dict_base_size = dictionary_base.size();
		unsigned int dict_full_size = dictionary_full.size();
		file.write((char*)&dict_base_size, sizeof(dict_base_size));
		file.write((char*)&dict_full_size, sizeof(dict_full_size));
		TRM::Output::console("Dictionary base size = " + TRM::Strings::tostring(dict_base_size));
		TRM::Output::console("Dictionary full size = " + TRM::Strings::tostring(dict_full_size));
		
		//Now write the base array
		for (auto it = dictionary_base.begin(); it != dictionary_base.end(); it++)
		{
			file.write((char*)&(it->first), sizeof(it->first));
			it->second.WriteToFile(&file);
		}

		//The full array
		for (auto it = dictionary_full.begin(); it != dictionary_full.end(); it++)
		{
			file.write((char*)&(it->first), sizeof(it->first));
			it->second.WriteToFile(&file);
		}

		file.close();
	}
	catch (int e)
	{
		TRM::Output::debug("Marching Cube Dictionary saving failed.");
		return false;
	}
	return true;
}

bool MarchingCubeDictionary::Load(std::string filename)
{
	try
	{
		std::ifstream file;

		//Open in binary mode (no character type processing such as newline)
		file.open(filename, std::ios::binary);

		if (!file)
		{
			TRM::Output::debug("Can't open(1) marchingcube dictionary file " + filename);
			return false;
		}
		else if (!file.is_open())
		{
			TRM::Output::debug("Can't open(2) marchingcube dictionary file " + filename);
			return false;
		}

		//Read the dictionary sizes first
		unsigned int dict_base_size;
		unsigned int dict_full_size;
		file.read((char*)&dict_base_size, sizeof(dict_base_size));
		file.read((char*)&dict_full_size, sizeof(dict_full_size));
		TRM::Output::debug("Dictionary base size = " + TRM::Strings::tostring(dict_base_size));
		TRM::Output::debug("Dictionary full size = " + TRM::Strings::tostring(dict_full_size));
		//Now write the base array
		dictionary_base.clear();
		//dictionary_base.image_resized_flag(dict_base_size);
		TRM::Output::debug("Reading dictionary base.");
		for (int n=0;n<dict_base_size;n++)
		{
			unsigned char key; //Key type is important! char for base, int for full
			file.read((char*)&(key), sizeof(key));
			MarchingCube value;
			value.ReadFromFile(&file);
			dictionary_base[key] = value;
		}

		//The full array
		dictionary_full.clear();
		//dictionary_full.image_resized_flag(dict_full_size);
		TRM::Output::debug("Reading dictionary full.");
		for (int n = 0; n<dict_full_size; n++)
		{
			unsigned int key; //Key type is important! char for base, int for full
			file.read((char*)&(key), sizeof(key));
			//TRM::Output::debug("Read key " + TRM::Strings::tostring(key));
			MarchingCube value;
			value.ReadFromFile(&file);
			//TRM::Output::debug("Read value " + TRM::Strings::tostring(value.case_base));
			dictionary_full[key] = value;
		}

		file.close();
	}
	catch (int e)
	{
		TRM::Output::debug("Marching Cube Dictionary loading failed.");
		return false;
	}
	TRM::Output::debug("Marching Cube Dictionary loading finished.");
	return true;
}

void MarchingCubeDictionary::Build_Background()
{
	TRM::Output::console("Defining base cases");
	define_basecases();
	TRM::Output::console("Defining full cases");
	define_fullcases();
	TRM::Output::console("Filling dictionary");
	fill_dictionary();
	TRM::Output::console("Marching Cube Dictionary Finished");
	build_finished = true;
}

void MarchingCubeDictionary::define_basecases()
{
	basis_base.clear();

	MarchingCube mc;

	mc.case_base = MarchingCubeCases::BaseCase::_01;
	mc.corner_values[2] = true;
	//mc.SaddleToCheck
	MarchingCube mc1 = mc.Clone();
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_02;
	mc.corner_values[2] = true;
	mc.corner_values[3] = true;
	//mc.SaddleToCheck
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_03;
	mc.corner_values[1] = true;
	mc.corner_values[2] = true;
	mc.saddles_to_check[0] = true;
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_04;
	mc.corner_values[2] = true;
	mc.corner_values[5] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_05;
	mc.corner_values[3] = true;
	mc.corner_values[6] = true;
	mc.corner_values[7] = true;
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_06;
	mc.corner_values[2] = true;
	mc.corner_values[3] = true;
	mc.corner_values[5] = true;
	mc.saddles_to_check[3] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_07;
	mc.corner_values[0] = true;
	mc.corner_values[3] = true;
	mc.corner_values[5] = true;
	mc.saddles_to_check[0] = true;
	mc.saddles_to_check[2] = true;
	mc.saddles_to_check[3] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_08;
	mc.corner_values[2] = true;
	mc.corner_values[3] = true;
	mc.corner_values[6] = true;
	mc.corner_values[7] = true;
	//mc.saddles_to_check[6] = true //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_09;
	mc.corner_values[2] = true;
	mc.corner_values[4] = true;
	mc.corner_values[6] = true;
	mc.corner_values[7] = true;
	//mc.saddles_to_check[6] = true //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_10;
	mc.corner_values[0] = true;
	mc.corner_values[2] = true;
	mc.corner_values[5] = true;
	mc.corner_values[7] = true;
	mc.saddles_to_check[2] = true;
	mc.saddles_to_check[4] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_11;
	mc.corner_values[2] = true;
	mc.corner_values[6] = true;
	mc.corner_values[7] = true;
	mc.corner_values[5] = true;
	//mc.saddles_to_check[2] = False
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_12;
	mc.corner_values[0] = true;
	mc.corner_values[3] = true;
	mc.corner_values[6] = true;
	mc.corner_values[7] = true;
	mc.saddles_to_check[0] = true;
	mc.saddles_to_check[1] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	mc.Clear();
	mc.case_base = MarchingCubeCases::BaseCase::_13;
	mc.corner_values[2] = true;
	mc.corner_values[1] = true;
	mc.corner_values[4] = true;
	mc.corner_values[7] = true;
	mc.saddles_to_check[0] = true;
	mc.saddles_to_check[1] = true;
	mc.saddles_to_check[2] = true;
	mc.saddles_to_check[3] = true;
	mc.saddles_to_check[4] = true;
	mc.saddles_to_check[5] = true;
	mc.saddles_to_check[6] = true; //: mc.saddles_to_check[7] = true
	basis_base[mc.case_base] = mc.Clone();

	//Inverses
	std::vector<MarchingCubeCases::BaseCase> cases_so_far;
	for (auto it = basis_base.begin(); it != basis_base.end(); it++)
	{
		cases_so_far.push_back(it->first); //Collect all the keys...
	}
	std::vector<MarchingCubeCases::BaseCase>::iterator it2;
	for (auto it = cases_so_far.begin(); it != cases_so_far.end(); it++)
	{
		MarchingCube inverted_mc = basis_base[*it].InverseClone();
		//inverted_mc.case_base will be inverted by the InverseClone() function, so just add it straight in
		basis_base[inverted_mc.case_base] = inverted_mc;
	}

	TRM::Output::debug("Base cases defined.");
}

void MarchingCubeDictionary::define_fullcases()
{
	TRM::Output::debug("Defining full cases.");
	basis_full.clear();
	MarchingCube mc;


	mc = basis_base[MarchingCubeCases::BaseCase::_01].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_01_0;
	mc.triangles = { 5, 1, 6 };
	basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());

	mc = basis_base[MarchingCubeCases::BaseCase::_02].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_02_0;
	//mc.SaddleValue
	mc.triangles = { 7, 3, 6, 3, 1, 6 };
	basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());

	mc = basis_base[MarchingCubeCases::BaseCase::_03].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_03_1;
	mc.saddle_values[0] = false;
	mc.triangles = { 4, 0, 3, 5, 1, 6 };
	basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());

	mc.case_full = MarchingCubeCases::FullCase::_03_2;
	mc.saddle_values[0] = true;
	//mc.triangles = {1, 6, 0, 0, 6, 4, 6, 5, 4, 4, 5, 3};
	mc.triangles = { 4, 0, 3, 5, 1, 6, 3, 0, 5, 5, 0, 1 };
	basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());

	//Only takes one true to confirm 04_1_1_Inverse, but takes two falses to confirm 04_1_1 (remember that they get inverted)
	mc = basis_base[MarchingCubeCases::BaseCase::_04].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_04_1_1;
	mc.triangles = { 5, 1, 6, 8, 4, 10 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());

	//Similarly, only takes one true to confirm 04_1_2, but takes two falses to confirm 04_1_2_Inverse (remember that they get inverted)
	mc.case_full = MarchingCubeCases::FullCase::_04_1_2;
	mc.triangles = { 5, 1, 4, 1, 6, 8, 5, 10, 6, 1, 8, 4, 6, 10, 8, 5, 4, 10 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.Clone());

	mc = basis_base[MarchingCubeCases::BaseCase::_05].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_05_0;
	mc.triangles = { 6, 3, 5, 6, 9, 3, 9, 10, 3 };
	basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());

	mc = basis_base[MarchingCubeCases::BaseCase::_06].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_06_1_1;
	mc.saddle_values[3] = false;
	mc.triangles = { 7, 3, 6, 3, 1, 6, 8, 4, 10 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());

	mc.case_full = MarchingCubeCases::FullCase::_06_1_2;
	mc.triangles = { 3, 1, 8, 3, 8, 4, 7, 3, 4, 7, 4, 10, 6, 8, 1, 7, 10, 6, 6, 10, 8 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.InverseClone());

	mc.case_full = MarchingCubeCases::FullCase::_06_2;
	mc.saddle_values[3] = true;
	mc.triangles = { 7, 3, 6, 3, 1, 6, 10, 4, 3, 3, 7, 10, 8, 4, 10 };
	//mc.triangles = {1, 8, 4, 1, 6, 8, 6, 10, 8, 6, 7, 10, 1, 4, 3}
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc = basis_base[MarchingCubeCases::BaseCase::_07].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_07_1;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = false;
	mc.saddle_values[3] = false;
	mc.triangles = { 1, 0, 2, 5, 7, 3, 8, 4, 10 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_07_2;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = false;
	mc.triangles = { 1, 0, 2, 5, 7, 3, 8, 4, 10, 2, 0, 4, 2, 4, 8 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_07_3;
	mc.saddle_values[0] = true;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = false;
	mc.triangles = { 1, 0, 2, 5, 7, 3, 8, 4, 10, 2, 0, 4, 2, 4, 8, 3, 0, 5, 5, 0, 1 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_07_4_1;
	mc.saddle_values[0] = true;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.triangles = { 0, 4, 3, 5, 2, 1, 5, 8, 2, 5, 7, 8, 7, 10, 8 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_07_4_2;
	mc.saddle_values[0] = true;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.triangles = { 1, 0, 2, 5, 7, 3, 8, 4, 10, 2, 0, 4, 2, 4, 8, 3, 0, 5, 5, 0, 1, 4, 3, 7, 10, 4, 7 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());

	//Has no inverse
	mc = basis_base[MarchingCubeCases::BaseCase::_08].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_08_0;
	mc.triangles = { 1, 9, 3, 3, 9, 10 };
	basis_full.push_back(mc.Clone());

	//Has no inverse
	mc = basis_base[MarchingCubeCases::BaseCase::_09].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_09_0;
	mc.triangles = { 5, 2, 10, 5, 1, 2, 2, 8, 10, 5, 10, 7 };
	basis_full.push_back(mc.Clone());

	mc = basis_base[MarchingCubeCases::BaseCase::_10].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_10_1_1;
	mc.saddle_values[2] = false;
	mc.saddle_values[4] = false;
	mc.triangles = { 5, 0, 6, 6, 0, 2, 11, 8, 7, 7, 8, 4 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());

	mc.case_full = MarchingCubeCases::FullCase::_10_1_2;
	mc.saddle_values[2] = false;
	mc.saddle_values[4] = false;
	mc.triangles = { 0, 2, 4, 4, 2, 8, 5, 0, 7, 7, 0, 4, 6, 5, 11, 11, 5, 7, 6, 11, 2, 11, 8, 2 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_10_2;
	mc.saddle_values[2] = false;
	mc.saddle_values[4] = true;
	mc.triangles = { 2, 6, 5, 2, 5, 0, 5, 6, 7, 7, 6, 11, 11, 8, 7, 4, 7, 8 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	//Has no inverse
	mc = basis_base[MarchingCubeCases::BaseCase::_11].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_11_0;
	mc.triangles = { 5, 1, 9, 7, 5, 9, 7, 9, 8, 7, 8, 4 };
	basis_full.push_back(mc.Clone());

	mc = basis_base[MarchingCubeCases::BaseCase::_12].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_12_1_1;
	mc.saddle_values[0] = false;
	mc.saddle_values[1] = false;
	mc.triangles = { 0, 2, 1, 6, 9, 5, 5, 9, 3, 9, 10, 3 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());

	mc.case_full = MarchingCubeCases::FullCase::_12_1_2;
	mc.saddle_values[0] = false;
	mc.saddle_values[1] = false;
	mc.triangles = { 5, 1, 0, 5, 0, 3, 3, 0, 10, 10, 0, 9, 9, 0, 2, 9, 2, 6, 6, 2, 1, 6, 1, 5 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_12_2;
	mc.saddle_values[0] = true;
	mc.saddle_values[1] = false;
	mc.triangles = { 0, 2, 1, 3, 0, 5, 5, 0, 1, 5, 6, 9, 5, 9, 3, 3, 9, 10 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc = basis_base[MarchingCubeCases::BaseCase::_13].Clone();
	mc.case_full = MarchingCubeCases::FullCase::_13_1;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = false;
	mc.saddle_values[3] = false;
	mc.triangles = { 5, 1, 6, 4, 0, 3, 11, 10, 7, 2, 8, 9 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_13_2;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = false;
	mc.triangles = { 5, 1, 6, 4, 0, 3, 11, 10, 7, 2, 8, 9, 2, 0, 4, 2, 4, 8 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_13_3;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.triangles = { 5, 1, 6, 4, 0, 3, 11, 10, 7, 2, 8, 9, 2, 0, 4, 2, 4, 8, 3, 7, 10, 3, 10, 4 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_13_4;
	mc.saddle_values[0] = true;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.triangles = { 5, 1, 6, 4, 0, 3, 11, 10, 7, 2, 8, 9, 2, 0, 4, 2, 4, 8, 3, 7, 10, 3, 10, 4, 5, 3, 0, 5, 0, 1 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone()); basis_full.push_back(mc.InverseClone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone()); basis_full.push_back(mc.Clone());

	//Has no inverse
	mc.case_full = MarchingCubeCases::FullCase::_13_5_1;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.saddle_values[5] = true;
	mc.triangles = { 5, 1, 6, 4, 8, 10, 3, 7, 0, 0, 7, 11, 0, 11, 2, 2, 11, 9 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::BothOut); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::FalseAndTrue); basis_full.push_back(mc.Clone());

	mc.case_full = MarchingCubeCases::FullCase::_13_5_2;
	mc.saddle_values[0] = false;
	mc.saddle_values[2] = true;
	mc.saddle_values[3] = true;
	mc.saddle_values[5] = true;
	mc.triangles = { 5, 1, 6, 0, 4, 2, 2, 4, 8, 2, 8, 9, 9, 8, 11, 11, 8, 10, 11, 10, 7, 7, 10, 3, 3, 10, 4, 4, 0, 3 };
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyFalse); basis_full.push_back(mc.Clone());
	mc.EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase::OnlyTrue); basis_full.push_back(mc.InverseClone());
}

void MarchingCubeDictionary::fill_dictionary()
{
	
	for (auto bc_it = basis_base.begin(); bc_it != basis_base.end(); bc_it++)
	{
		MarchingCube thiscube = bc_it->second.Clone();
		for (int rotx = 0; rotx <= 3; rotx++)
		{
			for (int rotz = 0; rotz <= 3; rotz++)
			{
				for (int roty = 0; roty <= 3; roty++)
				{
					for (int flip = 0; flip <= 1; flip++)
					{
						//if the dictionary_base doesn't contain a value for this key, add it
						if (dictionary_base.count(thiscube.PrimaryFlag()) == 0) 
						{
							dictionary_base[thiscube.PrimaryFlag()] = thiscube.Clone();
						}
						else
						{
							unsigned long stored_stc = dictionary_base[thiscube.PrimaryFlag()].saddles_to_check.to_ulong();
							unsigned long this_stc = thiscube.saddles_to_check.to_ulong();
							if (stored_stc != this_stc)
							{
								TRM::Output::debug("Dictionary building error.");
							}
						}
						thiscube.FlipThroughZ();
					}
					thiscube.Rotate90AroundPosY();
				}
				thiscube.Rotate90AroundPosZ();
			}
			thiscube.Rotate90AroundPosX();
		}
	}

	TRM::Output::console("Base cases filled.");

	int severe_ambiguous_cases = 0;
	int ambiguous_cases = 0;
	for (auto fc_it = basis_full.begin(); fc_it != basis_full.end(); fc_it++)
	{
		MarchingCube thiscube = fc_it->Clone();
		for (int rotx = 0; rotx <= 3; rotx++)
		{
			for (int rotz = 0; rotz <= 3; rotz++)
			{
				for (int roty = 0; roty <= 3; roty++)
				{
					for (int flip = 0; flip <= 1; flip++)
					{
						//if the dictionary_base doesn't contain a value for this key, add it
						if (dictionary_full.count(thiscube.TertiaryFlag()) == 0)
						{
							//TRM::Output::console("Adding case " + TRM::Strings::tostring(thiscube.TertiaryFlag()));
							std::string casestring = MarchingCubeCases::FullCase_ToString(thiscube.case_full);
							dictionary_full[thiscube.TertiaryFlag()] = thiscube.Clone();
						}
						else
						{
							std::vector<unsigned int> stored_stc = dictionary_full[thiscube.TertiaryFlag()].triangles;
							std::vector<unsigned int> this_stc = thiscube.triangles;
							if(stored_stc.size() != this_stc.size())
							{
								severe_ambiguous_cases += 1;
							}
							else
							{
								unsigned int start = 0;
								for (int n = 0; n < stored_stc.size(); n++)
								{
									if (this_stc[n] == stored_stc[0])
									{
										start = n;
										break;
									}
								}
								for (int n = 0; n < stored_stc.size(); n++)
								{
									int m = start + n;
									if (m >= stored_stc.size()) { m -= stored_stc.size(); }
									if (this_stc[m] != stored_stc[n])
									{
										ambiguous_cases += 1;
										break;
									}
								}
							}
						}
						thiscube.FlipThroughZ();
					}
					thiscube.Rotate90AroundPosY();
				}
				thiscube.Rotate90AroundPosZ();
			}
			thiscube.Rotate90AroundPosX();
		}
	}
	TRM::Output::console("Full cases filled.");

	TRM::Output::debug(TRM::Strings::tostring(ambiguous_cases+ severe_ambiguous_cases) + " ambiguous cases during dictionary building, " +
		TRM::Strings::tostring(severe_ambiguous_cases) + " of which have different triangle counts."); //These are unavoidable. Probably need improvements to the dictionary building algorithm and may be responsible for troublesome cases.
}

