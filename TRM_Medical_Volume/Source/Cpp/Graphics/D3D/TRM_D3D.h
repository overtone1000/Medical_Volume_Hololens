#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include <cmath>
#include "..\..\Common\TRM.h"
#include "Wincodec.h" //For image processing for texture creation

#pragma comment(lib, "windowscodecs.lib")

using namespace DirectX;

namespace TRM
{
	namespace DXMathHelper
	{
		bool float_equal(float val1, float val2, float epsilon);
		bool xmfloat3_equal(XMFLOAT3 v1, XMFLOAT3 v2, float epsilon);
		void xmfloat3_copy(XMFLOAT3* from, XMFLOAT3* to);
		void xmfloat3_cross(XMFLOAT3 v1, XMFLOAT3 v2, XMFLOAT3 *return_vector);
		float xmfloat3_dot(XMFLOAT3 v1, XMFLOAT3 v2);
		float xmfloat3_anglebetween(XMFLOAT3 v1, XMFLOAT3 v2);
		float xmfloat3_length(XMFLOAT3 v);
		std::string xmfloat3_tostring(XMFLOAT3 v);
		XMFLOAT3 xmfloat3_rotate(XMFLOAT3 rotate_0, XMFLOAT3 origin, XMFLOAT3 axis, float angle);
		XMFLOAT3 xmfloat3_norm(XMFLOAT3 v);
		XMFLOAT3 xmfloat3_component_add(XMFLOAT3 v1, XMFLOAT3 v2);
		XMFLOAT3 xmfloat3_component_subtract(XMFLOAT3 v1, XMFLOAT3 v2);
		XMFLOAT3 xmfloat3_component_multiply(XMFLOAT3 v1, XMFLOAT3 v2);
		XMFLOAT3 xmfloat3_component_divide(XMFLOAT3 v1, XMFLOAT3 v2);
		XMFLOAT3 xmfloat3_component_average(XMFLOAT3 v1, XMFLOAT3 v2, float fraction);
		XMFLOAT3 xmfloat3_component_add(XMFLOAT3 v1, float f);
		XMFLOAT3 xmfloat3_component_subtract(XMFLOAT3 v1, float f);
		XMFLOAT3 xmfloat3_component_multiply(XMFLOAT3 v1, float f);
		XMFLOAT3 xmfloat3_component_divide(XMFLOAT3 v1, float f);
		XMFLOAT3 xmfloat3_lerp(XMFLOAT3 start, XMFLOAT3 end, float along);
		XMFLOAT4X4 xmfloat4X4_inverse(XMFLOAT4X4 m);
		void xmfloat3_to_float3(XMFLOAT3 v, float* outval);
		XMFLOAT3 Transform(XMFLOAT3 from_vector, XMMATRIX* transform);
		float PointPlaneDistance(XMFLOAT3 v, XMFLOAT3 plane_p[3]);
		bool LinePlaneIntersection(XMFLOAT3 line_p[2], XMFLOAT3 plane_p[3], XMFLOAT3* result);

		namespace Constants
		{
			namespace Universal
			{
				const double PI = 3.1415926535897;
				const XMFLOAT3 origin(0, 0, 0);
			}
			namespace RightHandedCoordinateSystem //This is for the HoloLens (https://docs.microsoft.com/en-us/windows/mixed-reality/coordinate-systems)
			{
				//These are wrong, but there are some portions of the left handed coordinate system embedded in other classes
				const XMFLOAT3 up(0, -1, 0);
				const XMFLOAT3 forward(0, 0, 1);

				//These are correct per the reference above
				//const XMFLOAT3 up(0, 1, 0);
				//const XMFLOAT3 down(0, -1, 0);
				//const XMFLOAT3 forward(0, 0, -1);
				//const XMFLOAT3 backward(0, 0, 1);
				//const XMFLOAT3 right(1, 0, 0);
				//const XMFLOAT3 left(-1, 0, 0);
			}
		}
	}

	namespace D3D
	{
		namespace Textures
		{
			bool Create2DTextureFromFile(ID3D11Device* device, std::wstring filename, ID3D11Texture2D** texture, ID3D11ShaderResourceView** resourceview);
		}
	}
};