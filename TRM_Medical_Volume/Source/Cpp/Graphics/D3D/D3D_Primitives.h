#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include <cmath>
#include "..\..\Common\TRM.h"
#include "..\Common\ShaderCommons.h"
#include "..\Common\Mesh.h"
#include "..\Common\Transform2D.h"
#include "..\Common\ShaderSet.h"
#include "..\Win32\TRM_Win32.h"

using namespace DirectX;

namespace D3D_Primitives
{
	class Circle
	{
	public:
		Circle(ID3D11Device* dev);
		~Circle();

		void SetPosition(XMFLOAT2 pos, Transform2D* underlying_transform);
		void SetRadius(float rad, Transform2D* underlying_transform);
		void SetColor(XMFLOAT4 color, ID3D11Device* dev);
		void SetUnderlyingTransform(Transform2D* underlying_transform);

		void UpdateMatrixBuffers(ID3D11Device* dev);
		void Render(ID3D11DeviceContext* con);

	private:
		void CalculateTransform(Transform2D* underlying_transform);

		XMFLOAT2 position = XMFLOAT2(0,0);
		float radius = 1.0f;
		bool hidden = true;
		static Mesh<ShaderCommons::InputLayouts::Pos2::Vertex> mesh;
		static ShaderSet primline_shader;
		static bool statics_initialized;
		static std::mutex static_initialization_mutex;

		static void InitializeMesh(ID3D11Device* dev);
		static void InitializeShaders(ID3D11Device* dev);
		void InitializeColorBuffer(ID3D11Device* dev);

		ID3D11Buffer** GetColorBuffer();

		struct ColorBuffer
		{
			XMFLOAT4 color = XMFLOAT4(1, 1, 1, 1);
		};
		static_assert((sizeof(ColorBuffer) % 16) == 0, "Constant Buffer size must be 16-byte aligned");
		ColorBuffer color_buf_data;
		ID3D11Buffer* color_buf=nullptr;

		Transform2D transform;
	};
	
};