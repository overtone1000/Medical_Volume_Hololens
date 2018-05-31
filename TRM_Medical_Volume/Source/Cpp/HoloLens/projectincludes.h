#pragma once

#include <d3d11_4.h> //DirectXHelper needs this for the non pch files

//#define TRM_HOLOGRAPHIC_TESTING1
#define TRM_HOLOGRAPHIC_TESTING2

#if defined(TRM_HOLOGRAPHIC_TESTING1)
#include "Common\DirectXHelper.h"
#include "Content\ShaderStructures.h"
#elif defined(TRM_HOLOGRAPHIC_TESTING2)
//#include "C:\Users\Tyler\Dropbox\My Programs\Visual Studio\Holographic_Testing02_SpatialMapping\cpp\Common\DirectXHelper.h"
//#include "C:\Users\Tyler\Dropbox\My Programs\Visual Studio\Holographic_Testing02_SpatialMapping\cpp\Content\ShaderStructures.h"
# include "..\..\..\..\Holographic_Testing02_SpatialMapping\cpp\Common\DirectXHelper.h"
# include "..\..\..\..\Holographic_Testing02_SpatialMapping\cpp\Content\ShaderStructures.h"

#endif