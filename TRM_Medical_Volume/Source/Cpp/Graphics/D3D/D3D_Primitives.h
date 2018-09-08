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
#include "D3D_Renderable.h"

using namespace DirectX;

namespace D3D_Primitives
{
	class Circle : public D3D_Renderable
	{
	public:
		Circle(ID3D11Device* dev);
		~Circle();

		void SetPosition(XMFLOAT2 pos, XMMATRIX* underlying_transform);
		void SetRadius(float rad, XMMATRIX* underlying_transform);
		void SetColor(XMFLOAT4 color, ID3D11Device* dev);
		void SetUnderlyingTransform(XMMATRIX* underlying_transform);

		XMFLOAT2 GetPosition();
		float GetRadius();

		void Update(ID3D11Device* dev);
		void Render(ID3D11DeviceContext* con);

	private:
		void CalculateTransform(XMMATRIX* underlying_transform);

		XMFLOAT2 position = XMFLOAT2(0,0);
		float radius = 100.0f;
		bool hidden = true;
		Mesh<ShaderCommons::InputLayouts::Pos2::Vertex> mesh;
		ShaderSet primline_shader;
		bool statics_initialized;
		std::mutex static_initialization_mutex;

		void InitializeMesh(ID3D11Device* dev);
		void InitializeShaders(ID3D11Device* dev);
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