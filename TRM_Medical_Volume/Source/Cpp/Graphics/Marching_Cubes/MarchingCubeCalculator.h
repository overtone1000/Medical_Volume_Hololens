#pragma once

#include "MarchingCubeCases.h"
//#include "Medical_Volume.h"
#include <complex>
#include "..\..\D3D\DXMathHelper.h"
#include "..\..\Medical_Volume\Data_3D.h"
#include "MarchingCubeDictionary.h"

class MarchingCubeCalculator
{

public:
	MarchingCubeCalculator();
	~MarchingCubeCalculator();

	VoxelCube<float> cube_values;
	bool FaceSaddle_IsSolid(int FaceIndex, double Threshold);
	MarchingCubeCases::InternalSaddleCase MarchingCubeCalculator::InternalSaddle_Bits(double Threshold);

	XMFLOAT3 MarchingCubeCalculator::EdgeLocation(int EdgeIndex, double ThresholdValue);
	XMFLOAT3 EdgeNormal(int EdgeIndex, double ThresholdValue);
private:
	struct Saddle
	{
		XMFLOAT3 position;
		double value;
	};
	
	static std::vector<std::vector<double>> CornerCoordinates;
	//std::vector<double> CornerCoordinates(int CornerIndex);
	static std::vector<std::vector<int>> FaceSaddleSetup;
	//std::vector<int> FaceSaddleSetup(int FaceIndex);

	static std::vector<std::vector<int>> EdgeSetup;
	//std::vector<int> EdgeSetup(int EdgeIndex);

	std::vector<double> FaceSaddle_LocationOnFace(int FaceIndex);
	std::vector<double> FaceSaddleLocation(int FaceIndex);
	double FaceSaddleValue(int FaceIndex);
	
	double PointValue(std::vector<double> location);
	double PointValue(XMFLOAT3 location);
	std::vector<std::vector<double>> InternalSaddleLocations();
	bool IsInBox(XMFLOAT3 vec);
	bool IsInBox(std::vector<double> vec);
	std::vector<double> InternalSaddleValues();
	std::vector<double> MarchingCubeCalculator::EdgeLocationVec(int EdgeIndex, double ThresholdValue);
	
	double dF_dx(std::vector<double> Position);
	double dF_dy(std::vector<double> Position);
	double dF_dz(std::vector<double> Position);
	
	Saddle face_saddles[8];
	Saddle internal_saddles[2];
};