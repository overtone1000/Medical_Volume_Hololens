
#include "MarchingCubeCalculator.h"

std::vector<std::vector<int>> MarchingCubeCalculator::EdgeSetup=
{
	{ 0, 1 },
	{ 0, 2 },
	{ 0, 4 },
	{ 1, 3 },
	{ 1, 5 },
	{ 2, 3 },
	{ 2, 6 },
	{ 3, 7 },
	{ 4, 5 },
	{ 4, 6 },
	{ 5, 7 },
	{ 6, 7 }
};

std::vector<std::vector<double>> MarchingCubeCalculator::CornerCoordinates=
{
	{ 0, 0, 0 },
	{ 1, 0, 0 },
	{ 0, 1, 0 },
	{ 1, 1, 0 },
	{ 0, 0, 1 },
	{ 1, 0, 1 },
	{ 0, 1, 1 },
	{ 1, 1, 1 }
};

std::vector<std::vector<int>> MarchingCubeCalculator::FaceSaddleSetup=
{
	{ 0, 1, 2, 3 },
	{ 4, 0, 6, 2 },
	{ 4, 5, 0, 1 },
	{ 1, 5, 3, 7 },
	{ 2, 3, 6, 7 },
	{ 5, 4, 7, 6 }
};

MarchingCubeCalculator::MarchingCubeCalculator()
{
}

MarchingCubeCalculator::~MarchingCubeCalculator()
{
}

/*
std::vector<double> MarchingCubeCalculator::CornerCoordinates(int CornerIndex) //Returns normalized corner coordinates
{
	switch (CornerIndex)
	{
	
	default: TRM::Output::debug("Invalid index."); return{ 0 };
	}
}

std::vector<int> MarchingCubeCalculator::FaceSaddleSetup(int FaceIndex)
{
	switch (FaceIndex)
	{
	case 0: return{ 0, 1, 2, 3 };
	case 1: return{ 4, 0, 6, 2 };
	case 2: return{ 4, 5, 0, 1 };
	case 3: return{ 1, 5, 3, 7 };
	case 4: return{ 2, 3, 6, 7 };
	case 5: return{ 5, 4, 7, 6 };
	default: TRM::Output::debug("Invalid face index."); return{ 0 };
	}
}
*/

/*
std::vector<int> MarchingCubeCalculator::EdgeSetup(int EdgeIndex)
{
	switch (EdgeIndex)
	{
	case 0: return{ 0, 1 };
	case 1: return{ 0, 2 };
	case 2: return{ 0, 4 };
	case 3: return{ 1, 3 };
	case 4: return{ 1, 5 };
	case 5: return{ 2, 3 };
	case 6: return{ 2, 6 };
	case 7: return{ 3, 7 };
	case 8: return{ 4, 5 };
	case 9: return{ 4, 6 };
	case 10: return{ 5, 7 };
	case 11: return{ 6, 7 };
	default: TRM::Output::debug("Invalid edge index."); return{ 0 };
	}
}
*/

std::vector<double> MarchingCubeCalculator::FaceSaddle_LocationOnFace(int FaceIndex)
{
	std::vector<int> faceindices = FaceSaddleSetup[FaceIndex];
	double facecornervals[4];
	std::vector<double> facecornercoords[4];

	for (int n = 0; n <= 3; n++)
	{
		facecornervals[n] = cube_values.corners[faceindices[n]];
		facecornercoords[n] = CornerCoordinates[faceindices[n]];
	}

	std::vector<double> retval(2);
	double denom = facecornervals[0] - facecornervals[1] - facecornervals[2] + facecornervals[3];
	retval[1] = (facecornervals[0] - facecornervals[1]) / denom;
	retval[0] = (facecornervals[0] - facecornervals[2]) / denom;

	return retval;
}

std::vector<double> MarchingCubeCalculator::FaceSaddleLocation(int FaceIndex)
{
	std::vector<int> faceindices = FaceSaddleSetup[FaceIndex];
	std::vector<double> locationonface = FaceSaddle_LocationOnFace(FaceIndex);
	double firstinterpolation[2][3];
	for (int n = 0; n <= 1; n++)
	{
		std::vector<double> cc0 = CornerCoordinates[faceindices[n * 2]];
		std::vector<double> cc1 = CornerCoordinates[faceindices[n * 2 + 1]];
		for (int m = 0; m <= 2; m++)
		{
			firstinterpolation[n][m] = cc0[m] * (1 - locationonface[0]) + cc1[m] * locationonface[1];
		}
	}

	std::vector<double> secondinterpolation(3);
	for (int m = 0; m <= 2; m++)
	{
		secondinterpolation[m] = firstinterpolation[0][m] * (1 - locationonface[1]) + firstinterpolation[1][m] * locationonface[1];
	}

	return secondinterpolation;
}

double MarchingCubeCalculator::FaceSaddleValue(int FaceIndex)
{
	std::vector<int> faceindices = FaceSaddleSetup[FaceIndex];
	std::vector<double> locationonface = FaceSaddle_LocationOnFace(FaceIndex);

	double firstinterpolation[2];
	for (int n = 0; n <= 1; n++)
	{
		firstinterpolation[n] = cube_values.corners[faceindices[n * 2]] * (1 - locationonface[0]) + cube_values.corners[faceindices[n * 2]] * locationonface[0];
	}

	double secondinterpolation = firstinterpolation[0] * (1 - locationonface[1]) + firstinterpolation[1] * locationonface[1];

	return secondinterpolation;
}

bool MarchingCubeCalculator::FaceSaddle_IsSolid(int FaceIndex, double Threshold)
{
	return FaceSaddleValue(FaceIndex) > Threshold;
}

double MarchingCubeCalculator::PointValue(std::vector<double> location)
{
	double firstinterpolation[4];
	for (int n = 0; n <= 3; n++)
	{
		firstinterpolation[n] = cube_values.corners[n * 2] * (1 - location[0]) + cube_values.corners[n * 2 + 1] * location[0];
	}
	double secondinterpolation[2];
	for (int n = 0; n <= 1; n++)
	{
		secondinterpolation[n] = firstinterpolation[n * 2] * (1 - location[1]) + firstinterpolation[n * 2 + 1] * location[1];
	}
	double thirdinterpolation;
	thirdinterpolation = secondinterpolation[0] * (1 - location[2]) + secondinterpolation[1] * location[2];

	return thirdinterpolation;
}

double MarchingCubeCalculator::PointValue(XMFLOAT3 location)
{
	std::vector<double> point;
	point[0] = location.x;
	point[1] = location.y;
	point[2] = location.z;
	return PointValue(point);
}

std::vector<std::vector<double>> MarchingCubeCalculator::InternalSaddleLocations()
{
	std::vector<std::vector<double>> returnval(2);
	returnval[0].resize(3);
	returnval[1].resize(3);

	double alpha1, alpha2;
	double beta1, beta2;
	double theta1, theta2;
	double epsilon1, epsilon2, epsilon3;

	//A - 0
	//B - 1
	//C - 2
	//D - 3
	//E - 4
	//F - 5
	//G - 6
	//H - 7

	alpha1 = cube_values.corners[0] - cube_values.corners[1];
	alpha2 = -cube_values.corners[0] + cube_values.corners[1] + cube_values.corners[4] - cube_values.corners[5];
	beta1 = cube_values.corners[0] - cube_values.corners[2];
	beta2 = -cube_values.corners[0] + cube_values.corners[2] + cube_values.corners[4] - cube_values.corners[6];
	theta1 = cube_values.corners[0] - cube_values.corners[1] - cube_values.corners[2] + cube_values.corners[3];
	theta2 = -cube_values.corners[0] + cube_values.corners[1] + cube_values.corners[2] - cube_values.corners[3] + cube_values.corners[4] - cube_values.corners[5] - cube_values.corners[6] + cube_values.corners[7];
	epsilon1 = cube_values.corners[4] - cube_values.corners[0];
	epsilon2 = cube_values.corners[0] - cube_values.corners[1] - cube_values.corners[4] + cube_values.corners[5];
	epsilon3 = cube_values.corners[0] - cube_values.corners[2] - cube_values.corners[4] + cube_values.corners[6];

	double quadratic_A, quadratic_B, quadratic_C;

	quadratic_A = epsilon1 * pow(theta2, 2) + epsilon2 * beta2 * theta2 + epsilon3 * alpha2 * theta2 + theta2 * beta2 * alpha2;
	quadratic_B = 2 * epsilon1 * theta1 * theta2 + epsilon2 * (beta1 * theta2 + beta2 * theta1) + epsilon3 * (alpha1 * theta2 + alpha2 * theta1) + theta2 * (beta1 * alpha2 + beta2 * alpha1);
	quadratic_C = epsilon1 * pow(theta1, 2) + epsilon2 * beta1 * theta1 + epsilon3 * alpha1 * theta1 + theta2 * beta1 * alpha1;

	std::complex<double> complex_vals[2];

	if (quadratic_A = 0) {
		if (quadratic_B = 0) {
			//Diagnostics.Debug.WriteLine("No internal saddle solution, approximating")
			complex_vals[0] = std::complex<double>(0.5, 0);
			complex_vals[1] = std::complex<double>(0.5, 0);
		}
		else {
			complex_vals[0] = std::complex<double>(-quadratic_C / quadratic_B, 0);
			complex_vals[1] = std::complex<double>(-quadratic_C / quadratic_B, 0);
		}
	}
	else {
		std::complex<double> c1 = std::complex<double>(pow(quadratic_B, 2) - 4 * quadratic_A * quadratic_C, 0);
		std::complex<double> sqrt_c1 = std::sqrt(c1);

		complex_vals[0] = (-quadratic_B - sqrt_c1) / (2 * quadratic_A);
		complex_vals[1] = (-quadratic_B + sqrt_c1) / (2 * quadratic_A);
	}


	for (int n = 0; n <= 1; n++)
	{
		returnval[n][2] = complex_vals[n].real();
		returnval[n][1] = ((alpha1 + alpha2 * complex_vals[n]) / (theta1 + theta2 * complex_vals[n])).real();
		returnval[n][0] = ((beta1 + beta2 * complex_vals[n]) / (theta1 + theta2 * complex_vals[n])).real();
	}
	//Diagnostics.Debug.WriteLine(returnval(0).ToString)
	//Diagnostics.Debug.WriteLine(returnval(1).ToString)
	return returnval;
}

bool MarchingCubeCalculator::IsInBox(XMFLOAT3 vec)
{
	return (vec.x > 0 && vec.x < 1
		&& vec.y > 0 && vec.y < 1
		&& vec.z > 0 && vec.z < 1);
}

bool MarchingCubeCalculator::IsInBox(std::vector<double> vec)
{
	for (int n = 0; n <= 2; n++)
	{
		if (vec[n] < 0 || vec[n]>1) {
			return false;
		}
	}
	return true;
}

std::vector<double> MarchingCubeCalculator::InternalSaddleValues()
{
	std::vector<double> retarr(2);
	retarr.resize(2);

	std::vector<std::vector<double>> saddlelocations = InternalSaddleLocations();

	for (int saddleindex = 0; saddleindex <= 1; saddleindex++)
	{
		retarr[saddleindex] = PointValue(saddlelocations[saddleindex]);
	}

	return retarr;
}

MarchingCubeCases::InternalSaddleCase MarchingCubeCalculator::InternalSaddle_Bits(double Threshold)
{
	std::vector<bool> vals(2);
	std::vector<bool> outs(2);
	std::vector<std::vector<double>> saddlelocations=InternalSaddleLocations();
	std::vector<double> saddlevalues(2);

	std::vector<double> FirstInterpolation(4);
	std::vector<double> SecondInterpolation(2);

	for (int saddleindex = 0; saddleindex <= 1; saddleindex++)
	{
		if (IsInBox(saddlelocations[saddleindex])) {
			outs[saddleindex] = false;
			saddlevalues[saddleindex] = PointValue(saddlelocations[saddleindex]);
			vals[saddleindex] = saddlevalues[saddleindex] >= Threshold;
		}
		else {
			outs[saddleindex] = true;
		}
	}



	//Both out: false/false
	//Only false: true/false
	//Only true: false/true
	//True and false: true/true
	if (outs[0] && outs[1]) { //both are out of the cube
		return MarchingCubeCases::InternalSaddleCase::BothOut;
	}
	else if (outs[0] != outs[1]) { //only one is in the cube
		if (!outs[0]) //outs[0] is not outside the cube
		{
			if (vals[0]) {
				return MarchingCubeCases::InternalSaddleCase::OnlyTrue;
			}
			else
			{
				return MarchingCubeCases::InternalSaddleCase::OnlyFalse;
			}
		}
		else //outs[1] is the one not outside the cube
		{
			if (vals[1]) {
				return MarchingCubeCases::InternalSaddleCase::OnlyTrue;
			}
			else
			{
				return MarchingCubeCases::InternalSaddleCase::OnlyFalse;
			}
		}
	}
	else { //both are inside the cube
		if (vals[0] == vals[1])
		{
			if (vals[0]) {
				return MarchingCubeCases::InternalSaddleCase::OnlyTrue;
			}
			else
			{
				return MarchingCubeCases::InternalSaddleCase::OnlyFalse;
			}
		}
		else {
			return MarchingCubeCases::InternalSaddleCase::FalseAndTrue; //The rare case that they are both inside the cube with values on opposite sides of the isosurface threshold
		}
	}
}

std::vector<double> MarchingCubeCalculator::EdgeLocationVec(int EdgeIndex, double ThresholdValue)
{
	std::vector<int> corner_indices = EdgeSetup[EdgeIndex];
	double interpolation_distance;


	if (cube_values.corners[corner_indices[1]] == cube_values.corners[corner_indices[0]]) {
		interpolation_distance = 0.5;
	}
	else {
		interpolation_distance = (ThresholdValue - cube_values.corners[corner_indices[0]]) / (cube_values.corners[corner_indices[1]] - cube_values.corners[corner_indices[0]]);
	}


	std::vector<double> retvec(3);
		
	for (int n = 0; n < 3; n++)
	{
		retvec[n] = (1 - interpolation_distance)*CornerCoordinates[corner_indices[0]][n] + interpolation_distance*CornerCoordinates[corner_indices[1]][n];
	}

	return retvec;
}

double MarchingCubeCalculator::dF_dx(std::vector<double> Position)
{
	return
		-(1 - Position[1]) * (1 - Position[2]) * cube_values.corners[0]
		+ (1 - Position[1]) * (1 - Position[2]) * cube_values.corners[1]
		- (Position[1]) * (1 - Position[2]) * cube_values.corners[2]
		+ (Position[1]) * (1 - Position[2]) * cube_values.corners[3]
		- (1 - Position[1]) * (Position[2]) * cube_values.corners[4]
		+ (1 - Position[1]) * (Position[2]) * cube_values.corners[5]
		- (Position[1]) * (Position[2]) * cube_values.corners[6]
		+ (Position[1]) * (Position[2]) * cube_values.corners[7];
}

double MarchingCubeCalculator::dF_dy(std::vector<double> Position)
{
	return
		-(1 - Position[0]) * (1 - Position[2]) * cube_values.corners[0]
		- (Position[0]) * (1 - Position[2]) * cube_values.corners[1]
		+ (1 - Position[0]) * (1 - Position[2]) * cube_values.corners[2]
		+ (Position[0]) * (1 - Position[2]) * cube_values.corners[3]
		- (1 - Position[0]) * (Position[2]) * cube_values.corners[4]
		- (Position[0]) * (Position[2]) * cube_values.corners[5]
		+ (1 - Position[0]) * (Position[2]) * cube_values.corners[6]
		+ (Position[0]) * (Position[2]) * cube_values.corners[7];
}

double MarchingCubeCalculator::dF_dz(std::vector<double> Position)
{
	return
		-(1 - Position[0]) * (1 - Position[1]) * cube_values.corners[0]
		- (Position[0]) * (1 - Position[1]) * cube_values.corners[1]
		- (1 - Position[0]) * (Position[1]) * cube_values.corners[2]
		- (Position[0]) * (Position[1]) * cube_values.corners[3]
		+ (1 - Position[0]) * (1 - Position[1]) * cube_values.corners[4]
		+ (Position[0]) * (1 - Position[1]) * cube_values.corners[5]
		+ (1 - Position[0]) * (Position[1]) * cube_values.corners[6]
		+ (Position[0]) * (Position[1]) * cube_values.corners[7];
}

XMFLOAT3 MarchingCubeCalculator::EdgeLocation(int EdgeIndex, double ThresholdValue)
{
	std::vector<double> l = EdgeLocationVec(EdgeIndex, ThresholdValue);
	return XMFLOAT3(l[0],l[1],l[2]);
}

XMFLOAT3 MarchingCubeCalculator::EdgeNormal(int EdgeIndex, double ThresholdValue)
{
	std::vector<double> EdgePosition = EdgeLocationVec(EdgeIndex, ThresholdValue);
	double dFdx, dFdy, dFdz;
	dFdx = dF_dx(EdgePosition);
	dFdy = dF_dy(EdgePosition);
	dFdz = dF_dz(EdgePosition);

	std::vector<XMFLOAT3> vec(2);
	XMFLOAT3 retvec;

	switch (EdgeIndex)
	{
	case 0: case 5: case 8: case 11: //base x
		vec[0] = { (float)(dFdy / dFdx), -1, 0 }; //+y
		vec[1] = { (float)(dFdz / dFdx), 0, -1 }; //+z
			//+y cross +z is +x
		TRM::TRM::DXMathHelper::xmfloat3_cross(vec[0], vec[1], &retvec);
		retvec = TRM::TRM::DXMathHelper::xmfloat3_component_multiply(retvec, -dFdx);
		break;
	case 1: case 3: case 9: case 10: //base y
		vec[0] = { 0, (float)(dFdz / dFdy), -1 }; //+z
		vec[1] = { -1, (float)(dFdx / dFdy), 0 }; //+x
			//+z cross +x is +y
		TRM::TRM::DXMathHelper::xmfloat3_cross(vec[0], vec[1], &retvec);
		retvec = TRM::TRM::DXMathHelper::xmfloat3_component_multiply(retvec, -dFdy);
		break;
	case 2: case 4: case 6: case 7: //base z
		vec[0] = { -1, 0, (float)(dFdx / dFdz) }; //+x
		vec[1] = { 0, -1, (float)(dFdy / dFdz) }; //+y
			//+x cross +y is +z
		TRM::TRM::DXMathHelper::xmfloat3_cross(vec[0], vec[1], &retvec);
		retvec = TRM::TRM::DXMathHelper::xmfloat3_component_multiply(retvec, -dFdz);
		break;
	}

	retvec = TRM::TRM::DXMathHelper::xmfloat3_norm(retvec);
	return retvec;
}