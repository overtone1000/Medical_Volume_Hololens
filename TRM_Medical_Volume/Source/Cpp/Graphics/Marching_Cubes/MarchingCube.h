#pragma once
 
#include <vector>
#include <map>
#include <bitset>
#include <algorithm>
#include "MarchingCubeCases.h"
#include "..\..\Common\TRM_utils.h"
#include <fstream>

class MarchingCube
{
	
public:
	MarchingCube();
	~MarchingCube();
	void Clear();
	MarchingCube Clone();
	MarchingCube InverseClone();
	
	unsigned char PrimaryFlag();
	unsigned int TertiaryFlag();
	std::bitset<12> vertices_used();

	MarchingCubeCases::BaseCase case_base;
	MarchingCubeCases::FullCase case_full;

	void Rotate90AroundPosZ();
	void Rotate90AroundPosY();
	void Rotate90AroundPosX();
	void FlipThroughZ();
	void EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase c);

	std::bitset<8> corner_values;
	std::bitset<8> saddles_to_check; //to save time, the dictionary tells which cases require which saddles to be checked based on the corner values
	std::bitset<8> saddle_values;
	
	bool isinverse = false; //building the dictionary is easier when using inverse cases
	std::vector<unsigned int> triangles;

	void WriteToFile(std::ofstream* file);
	void ReadFromFile(std::ifstream* file);

private:
	int PosZRotation_Index_Corner(int index);
	int PosZRotation_Index_Face(int index);
	int PosZRotation_Index_Edge(int index);
	int PosYRotation_Index_Corner(int index);
	int PosYRotation_Index_Face(int index);
	int PosYRotation_Index_Edge(int index);
	int PosXRotation_Index_Corner(int index);
	int PosXRotation_Index_Face(int index);
	int PosXRotation_Index_Edge(int index);
	int ZFlip_Index_Corner(int index);
	int ZFlip_Index_Face(int index);
	int ZFlip_Index_Edge(int index);
};