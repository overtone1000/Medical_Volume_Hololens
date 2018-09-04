#include "ShaderCommons.h"

D3D11_SAMPLER_DESC ShaderCommons::Samplers::Default::description()
{
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = 0;
	return samplerDesc;
}

std::vector<D3D11_INPUT_ELEMENT_DESC> ShaderCommons::InputLayouts::Pos3Col4::input_layout_description()
{
	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC color_input_description;
	color_input_description.SemanticName = "COLOR";
	color_input_description.SemanticIndex = 0;
	color_input_description.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	color_input_description.InputSlot = 0;
	color_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	color_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	color_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> retval =
	{
		vertex_input_description,
		color_input_description
	};

	return retval;
}

std::vector<D3D11_INPUT_ELEMENT_DESC> ShaderCommons::InputLayouts::Pos3Tex2::input_layout_description()
{
	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC texture_input_description;
	texture_input_description.SemanticName = "TEXCOORD";
	texture_input_description.SemanticIndex = 0;
	texture_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	texture_input_description.InputSlot = 0;
	texture_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	texture_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	texture_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> retval =
	{
		vertex_input_description,
		texture_input_description
	};

	return retval;
}

std::vector<D3D11_INPUT_ELEMENT_DESC> ShaderCommons::InputLayouts::Pos2::input_layout_description()
{
	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> retval =
	{
		vertex_input_description
	};

	return retval;
}
