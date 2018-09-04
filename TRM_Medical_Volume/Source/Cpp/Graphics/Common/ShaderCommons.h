#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include <vector>

using namespace DirectX;

namespace ShaderCommons
{
	namespace Samplers
	{
		namespace Default
		{
			D3D11_SAMPLER_DESC description();
		}
	}
	namespace InputLayouts
	{
		namespace Pos2
		{
			struct Vertex
			{
				XMFLOAT2 position;
			};
			std::vector<D3D11_INPUT_ELEMENT_DESC> input_layout_description();
		}
		namespace Pos3Col4
		{
			struct Vertex
			{
				XMFLOAT3 position;
				XMFLOAT4 color;
			};
			std::vector<D3D11_INPUT_ELEMENT_DESC> input_layout_description();
		}
		namespace Pos3Tex2
		{
			struct Vertex
			{
				XMFLOAT3 position;
				XMFLOAT2 tex;
			};
			std::vector<D3D11_INPUT_ELEMENT_DESC> input_layout_description();
		}
	}
};