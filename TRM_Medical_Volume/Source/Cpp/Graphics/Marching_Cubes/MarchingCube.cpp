
#include "MarchingCube.h"

MarchingCube::MarchingCube()
{
}

MarchingCube::~MarchingCube()
{
}

void MarchingCube::Clear()
{

	case_base = MarchingCubeCases::BaseCase::Other;
	case_full = MarchingCubeCases::FullCase::Other_0;

	corner_values.reset();
	saddles_to_check.reset();
	saddle_values.reset();
	isinverse = false;

	triangles.clear();
}

MarchingCube MarchingCube::Clone()
{
	MarchingCube retval;
	retval.case_base = this->case_base;
	retval.case_full = this->case_full;
	retval.isinverse = this->isinverse;
	retval.corner_values = std::bitset<8>(this->corner_values);
	retval.saddles_to_check = std::bitset<8>(this->saddles_to_check);
	retval.saddle_values = std::bitset<8>(this->saddle_values);

	retval.triangles = std::vector<unsigned int>();
	for (auto it = triangles.begin(); it != triangles.end(); it++)
	{
		retval.triangles.push_back(*it);
	}

	return retval;
}

MarchingCube MarchingCube::InverseClone()
{
	//Start with a simple clone
	MarchingCube retval = this->Clone();

	//Invert the corner values
	retval.corner_values.flip();

	//still check the same saddles, so don't flip saddles_to_check

	//Invert the is-inverse values
	retval.isinverse = !this->isinverse;

	//Flip the face values, but only if they are supposed to be checked
	for (int n = 0; n <= 6; n++)
	{
		if (this->saddles_to_check[n])
		{
			retval.saddle_values[n] = !this->saddle_values[n];
		}
	}
	//Don't flip the encoded internal saddle values 7 and 8. Leave them the same as they were from the clone.

	retval.case_base = MarchingCubeCases::base_case_inverse(this->case_base);
	retval.case_full = this->case_full; //No inverse function...hmm...in fact, originally, even base_case_inverse wasn't called? Confusing.

	//reverse the triangles
	retval.triangles.clear(); //Contains values from the cloning
	for (auto it = triangles.rbegin(); it != triangles.rend(); it++)
	{
		retval.triangles.push_back(*it);
	}

	return retval;
}

unsigned char MarchingCube::PrimaryFlag()
{
	return (unsigned char)(corner_values.to_ulong());
}

unsigned int MarchingCube::TertiaryFlag()
{
	unsigned int retval = corner_values.to_ulong();
	retval = retval << 8;
	retval = retval | saddle_values.to_ulong();
	return retval;
}

std::bitset<12> MarchingCube::vertices_used()
{
	std::bitset<12> b; //initializes to 0, 12 possible vertices

	std::vector<unsigned int>::iterator it;
	for (it = triangles.begin(); it != triangles.end(); it++)
	{
		b.set(*it); //if the index is in the triangles list, set it to true
	}

	return b;
}

void MarchingCube::Rotate90AroundPosZ()
{
	std::bitset<8> newcornval;
	std::bitset<8> newsadtocheck;
	std::bitset<8> newsadval;
	std::bitset<15> newvertused;

	for (int n = 0; n <= 7; n++) {
		newcornval[PosZRotation_Index_Corner(n)] = corner_values[n];
	}
	for (int n = 0; n <= 5; n++) {
		newsadtocheck[PosZRotation_Index_Face(n)] = saddles_to_check[n];
		newsadval[PosZRotation_Index_Face(n)] = saddle_values[n];
	}
	for (int n = 6; n <= 7; n++) {
		newsadtocheck[n] = saddles_to_check[n];
		newsadval[n] = saddle_values[n];
	}

	std::vector<unsigned int>::iterator it;
	std::vector<unsigned int> newtriangles;
	for (it = triangles.begin(); it != triangles.end(); it++)
	{
		newtriangles.push_back(PosZRotation_Index_Edge(*it));
	}

	if (triangles.size() > 0)
	{
		//TRM::Output::debug("Test");
	}
	triangles = newtriangles;

	corner_values = newcornval;
	saddles_to_check = newsadtocheck;
	saddle_values = newsadval;
}
void MarchingCube::Rotate90AroundPosY()
{
	std::bitset<8> newcornval;
	std::bitset<8> newsadtocheck;
	std::bitset<8> newsadval;
	std::bitset<15> newvertused;

	for (int n = 0; n <= 7; n++) {
		newcornval[PosYRotation_Index_Corner(n)] = corner_values[n];
	}
	for (int n = 0; n <= 5; n++) {
		newsadtocheck[PosYRotation_Index_Face(n)] = saddles_to_check[n];
		newsadval[PosYRotation_Index_Face(n)] = saddle_values[n];
	}
	for (int n = 6; n <= 7; n++) {
		newsadtocheck[n] = saddles_to_check[n];
		newsadval[n] = saddle_values[n];
	}

	std::vector<unsigned int>::iterator it;
	std::vector<unsigned int> newtriangles;
	for (it = triangles.begin(); it != triangles.end(); it++)
	{
		newtriangles.push_back(PosYRotation_Index_Edge(*it));
	}
	if (triangles.size() > 0)
	{
		//TRM::Output::debug("Test");
	}

	triangles = newtriangles;

	corner_values = newcornval;
	saddles_to_check = newsadtocheck;
	saddle_values = newsadval;
}

void MarchingCube::Rotate90AroundPosX()
{
	std::bitset<8> newcornval;
	std::bitset<8> newsadtocheck;
	std::bitset<8> newsadval;
	std::bitset<15> newvertused;

	for (int n = 0; n <= 7; n++) {
		newcornval[PosXRotation_Index_Corner(n)] = corner_values[n];
	}
	for (int n = 0; n <= 5; n++) {
		newsadtocheck[PosXRotation_Index_Face(n)] = saddles_to_check[n];
		newsadval[PosXRotation_Index_Face(n)] = saddle_values[n];
	}
	for (int n = 6; n <= 7; n++) {
		newsadtocheck[n] = saddles_to_check[n];
		newsadval[n] = saddle_values[n];
	}

	std::vector<unsigned int>::iterator it;
	std::vector<unsigned int> newtriangles;
	for (it = triangles.begin(); it != triangles.end(); it++)
	{
		newtriangles.push_back(PosXRotation_Index_Edge(*it));
	}
	if (triangles.size() > 0)
	{
		//TRM::Output::debug("Test");
	}
	triangles = newtriangles;
	corner_values = newcornval;
	saddles_to_check = newsadtocheck;
	saddle_values = newsadval;
}

void MarchingCube::FlipThroughZ()
{
	std::bitset<8> newcornval;
	std::bitset<8> newsadtocheck;
	std::bitset<8> newsadval;
	std::bitset<15> newvertused;

	for (int n = 0; n <= 7; n++) {
		newcornval[ZFlip_Index_Corner(n)] = corner_values[n];
	}
	for (int n = 0; n <= 5; n++) {
		newsadtocheck[ZFlip_Index_Face(n)] = saddles_to_check[n];
		newsadval[ZFlip_Index_Face(n)] = saddle_values[n];
	}
	for (int n = 6; n <= 7; n++) {
		newsadtocheck[n] = saddles_to_check[n];
		newsadval[n] = saddle_values[n];
	}

	//Reverse the list so the correct side is shown
	std::vector<unsigned int> newtriangles;
	for (auto it = triangles.rbegin(); it != triangles.rend(); it++)
	{
		newtriangles.push_back(ZFlip_Index_Edge(*it));
	}
	if (triangles.size() > 0)
	{
		//TRM::Output::debug("Test");
	}
	triangles = newtriangles;

	corner_values = newcornval;
	saddles_to_check = newsadtocheck;
	saddle_values = newsadval;
}

void MarchingCube::EncodeInternalSaddle(MarchingCubeCases::InternalSaddleCase c)
{
	switch (c)
	{
	case MarchingCubeCases::InternalSaddleCase::BothOut:
		saddle_values[6] = false;
		saddle_values[7] = false;
		break;
	case MarchingCubeCases::InternalSaddleCase::OnlyFalse:
		saddle_values[6] = true;
		saddle_values[7] = false;
		break;
	case MarchingCubeCases::InternalSaddleCase::OnlyTrue:
		saddle_values[6] = false;
		saddle_values[7] = true;
		break;
	case MarchingCubeCases::InternalSaddleCase::FalseAndTrue:
		saddle_values[6] = true;
		saddle_values[7] = true;
		break;
	default:
		saddle_values[6] = false;
		saddle_values[7] = false;
	}
}

void MarchingCube::WriteToFile(std::ofstream * file)
{
	//TRM::Output::console("Writing case base and case full, total size = " + TRM::Strings::tostring(sizeof(case_base)+sizeof(case_full)));
	file->write((char*)&(case_base), sizeof(case_base));
	file->write((char*)&(case_full), sizeof(case_full));

	for (int n = 0; n < 8; n++)
	{
		bool b;
		b = corner_values[n];
		file->write((char*)&(b), sizeof(b));
		b = saddles_to_check[n];
		file->write((char*)&(b), sizeof(b));
		b = saddle_values[n];
		file->write((char*)&(b), sizeof(b));
	}

	file->write((char*)&(isinverse), sizeof(isinverse));

	unsigned int triangle_count = triangles.size();
	file->write((char*)&(triangle_count), sizeof(triangle_count));
	
	if (triangle_count > 0)
	{
		//TRM::Output::console("Writing " + TRM::Strings::tostring(triangle_count) + " triangles.");
		file->write((char*)(triangles.data()), triangle_count * sizeof(unsigned int));
	}
	else
	{
		//TRM::Output::console("No triangles to write.");
	}
}

void MarchingCube::ReadFromFile(std::ifstream * file)
{
	//TRM::Output::console("Reading case base and case full, total size = " + TRM::Strings::tostring(sizeof(case_base) + sizeof(case_full)));
	file->read((char*)&(case_base), sizeof(case_base));
	file->read((char*)&(case_full), sizeof(case_full));

	//TRM::Output::debug("Reading corner values, saddles to check, and saddle values.");
	for (int n = 0; n < 8; n++)
	{
		bool b;
		file->read((char*)&(b), sizeof(b));
		corner_values[n] = b;
		file->read((char*)&(b), sizeof(b));
		saddles_to_check[n] = b;
		file->read((char*)&(b), sizeof(b));
		saddle_values[n] = b;
	}

	//TRM::Output::debug("Reading is inverse.");
	file->read((char*)&(isinverse), sizeof(isinverse));

	//TRM::Output::debug("Reading triangle count.");
	unsigned int triangle_count;
	file->read((char*)&(triangle_count), sizeof(triangle_count));
	//TRM::Output::debug("Triangle count is " + TRM::Strings::tostring(triangle_count));
	triangles.resize(triangle_count);

	if (triangle_count > 0)
	{
		//TRM::Output::debug("Reading triangles");
		file->read((char*)(triangles.data()), triangle_count * sizeof(unsigned int));
	}
}

int MarchingCube::PosZRotation_Index_Corner(int index)
{
	switch (index) {
	case 0: return 1; 
	case 1: return 3; 
	case 3: return 2; 
	case 2: return 0; 
	case 4: return 5; 
	case 5: return 7; 
	case 7: return 6; 
	case 6: return 4; 
	default: TRM::Output::console("Unexpected default PosZRotation_Index_Corner"); return index;
	}
}
int MarchingCube::PosZRotation_Index_Face(int index)
{
	switch (index) {
	case 0: return 0; 
	case 5: return 5; 
	case 2: return 3; 
	case 3: return 4; 
	case 4: return 1; 
	case 1: return 2; 
	default: TRM::Output::console("Unexpected default PosZRotation_Index_Face"); return index;
	}
}
int MarchingCube::PosZRotation_Index_Edge(int index)
{
	switch (index) {
	case 0: return 3; 
	case 3: return 5; 
	case 5: return 1; 
	case 1: return 0; 
	case 2: return 4; 
	case 4: return 7; 
	case 7: return 6; 
	case 6: return 2; 
	case 8: return 10; 
	case 10: return 11; 
	case 11: return 9; 
	case 9: return 8; 
	default: TRM::Output::console("Unexpected default PosZRotation_Index_Edge"); return index;
	}
}

int MarchingCube::PosYRotation_Index_Corner(int index)
{
	//0,1,5,4
	//2,3,7,6
	switch (index) {
	case 0: return 1; 
	case 1: return 5; 
	case 5: return 4; 
	case 4: return 0; 
	case 2: return 3; 
	case 3: return 7; 
	case 7: return 6; 
	case 6: return 2; 
	default: TRM::Output::console("Unexpected default PosYRotation_Index_Corner"); return index;
	}
}
int MarchingCube::PosYRotation_Index_Face(int index)
{
	//2,2
	//4,4
	//0,3,5,1
	switch (index) {
	case 2: return 2; 
	case 4: return 4; 
	case 0: return 3; 
	case 3: return 5; 
	case 5: return 1; 
	case 1: return 0; 
	default: TRM::Output::console("Unexpected default PosYRotation_Index_Face"); return index;
	}
}
int MarchingCube::PosYRotation_Index_Edge(int index)
{
	//0,4,8,2
	//3,10,9,1
	//5,7,11,6
	switch (index) {
	case 0: return 4; 
	case 4: return 8; 
	case 8: return 2; 
	case 2: return 0; 
	case 3: return 10; 
	case 10: return 9; 
	case 9: return 1; 
	case 1: return 3; 
	case 5: return 7; 
	case 7: return 11; 
	case 11: return 6; 
	case 6: return 5; 
	default: TRM::Output::console("Unexpected default PosYRotation_Index_Edge"); return index;
	}
}

int MarchingCube::PosXRotation_Index_Corner(int index)
{
	//0,2,6,4
	//1,3,7,5
	switch (index) {
	case 0: return 2; 
	case 2: return 6; 
	case 6: return 4; 
	case 4: return 0; 
	case 1: return 3; 
	case 3: return 7; 
	case 7: return 5; 
	case 5: return 1; 
	default: TRM::Output::console("Unexpected default PosXRotation_Index_Corner"); return index;
	}
}
int MarchingCube::PosXRotation_Index_Face(int index)
{
	//0,4,5,2
	//1,1
	//3,3
	switch (index) {
	case 0: return 4; 
	case 4: return 5; 
	case 5: return 2; 
	case 2: return 0; 
	case 1: return 1; 
	case 3: return 3; 
	default: TRM::Output::console("Unexpected default PosXRotation_Index_Face"); return index;
	}
}
int MarchingCube::PosXRotation_Index_Edge(int index)
{
	//1,6,9,2
	//0,5,11,8
	//3,7,10,4
	switch (index) {
	case 1: return 6; 
	case 6: return 9; 
	case 9: return 2; 
	case 2: return 1; 
	case 0: return 5; 
	case 5: return 11; 
	case 11: return 8; 
	case 8: return 0; 
	case 3: return 7; 
	case 7: return 10; 
	case 10: return 4; 
	case 4: return 3; 
	default: TRM::Output::console("Unexpected default PosXRotation_Index_Edge"); return index;
	}
}

int MarchingCube::ZFlip_Index_Corner(int index)
{
	switch (index) {
	case 0: return 4; 
	case 4: return 0; 
	case 1: return 5; 
	case 5: return 1; 
	case 2: return 6; 
	case 6: return 2; 
	case 3: return 7; 
	case 7: return 3; 
	default: TRM::Output::console("Unexpected default ZFlip_Index_Corner"); return index;
	}
}
int MarchingCube::ZFlip_Index_Face(int index)
{
	switch (index) {
	case 0: return 5; 
	case 5: return 0; 
	default: return index; 
	}
}
int MarchingCube::ZFlip_Index_Edge(int index)
{
	switch (index) {
	case 0: return 8; 
	case 8: return 0; 
	case 1: return 9; 
	case 9: return 1;
	case 3: return 10;
	case 10: return 3;
	case 5: return 11;
	case 11: return 5;
	default: return index;
	}
}