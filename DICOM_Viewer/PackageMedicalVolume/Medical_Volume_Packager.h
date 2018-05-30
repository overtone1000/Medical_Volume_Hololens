#pragma once

#include "stdafx.h"



#include "..\Common\TRM_utils.h"
#include "Data_2D.h"
#include "DCMTK_Operations.h"
#include "DCMTK_3DFileData.h"
#include "DXMathHelper.h"
#include "Data_3D.h"
#include "kdtree.h"
#include "Raycaster.h"

#include <string>
#include <vector>
#include <algorithm>

#include <DirectXMath.h>

using namespace DirectX;

int Convert_to_Medical_Volume(std::string directory, Data_3D<float>* vd);
int Convert_SyntheticData_to_Medical_Volume(std::string sourcefiley, Data_3D<float>* vd);
void Build_kdtree(std::string directory, Data_3D<float>* vd);
void Build_minmaxtree(std::string directory, Data_3D<float>* vd);