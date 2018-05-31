#pragma once
 
#include <vector>
//#include <map>
#include <unordered_map>
#include "MarchingCube.h"
#include "MarchingCubeCases.h"
#include "..\..\Common\TRM_utils.h"
#include <thread>
#include <fstream>

static class MarchingCubeDictionary
{

private:
	MarchingCubeDictionary();
	~MarchingCubeDictionary();

public:
	static std::unordered_map<unsigned char, MarchingCube> dictionary_base;
	static std::unordered_map<unsigned int, MarchingCube> dictionary_full;
	static void Build();
	static bool Save(std::string filename);
	static bool Load(std::string filename);

private:
	static bool build_finished;

	static void Build_Background();

	static std::map<MarchingCubeCases::BaseCase, MarchingCube> basis_base;
	static std::vector<MarchingCube> basis_full;

	static void define_basecases();
	static void define_fullcases();
	static void fill_dictionary();
};