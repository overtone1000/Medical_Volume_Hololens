#pragma once

#include "Common\TRM.h"

#include "stdafx.h"

#include "Medical_Volume\Data_2D.h"
#include "DCMTK\DCMTK_Operations.h"
#include "DCMTK\DCMTK_3DFileData.h"
#include "Graphics\D3D\DXMathHelper.h"
#include "Medical_Volume\Data_3D.h"
#include "Graphics\Common\kdtree.h"
#include "Graphics\Spatial\SpatialConfiguration.h"
#include "Graphics\Raycasting\Raycaster.h"

#include <string>
#include <vector>
#include <algorithm>

#include <DirectXMath.h>

using namespace DirectX;

int Convert_to_Medical_Volume(std::string directory, Data_3D<float>* vd);
int Convert_SyntheticData_to_Medical_Volume(std::string sourcefiley, Data_3D<float>* vd);
void Build_kdtree(std::string directory, Data_3D<float>* vd);
void Build_minmaxtree(std::string directory, Data_3D<float>* vd);