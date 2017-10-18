#pragma once

#include "Medical_Texture_Base.h"
#include "Data_3D.h"
#include "Raycaster.h"

class Medical_Texture3D : public Medical_Texture_Base {
public:
	struct VertexPositionTex3D
	{
		DirectX::XMFLOAT3 pos;
		DirectX::XMFLOAT3 tex;
	};
	Medical_Texture3D(ID3D11Device * dev);
	~Medical_Texture3D();
	ID3D11Texture3D* get_texture();
	bool CreateTexture();
	Data_3D<float> volumedata;
	void initialize_to_placeholder();
	void ReleaseData();
	void ReleaseResources();
	static const D3D11_INPUT_ELEMENT_DESC vertex_input_description();
	static const D3D11_INPUT_ELEMENT_DESC texture_input_description();
	static const D3D11_INPUT_ELEMENT_DESC color_input_description();
	static const D3D11_INPUT_ELEMENT_DESC normal_input_description();
	static const D3D11_INPUT_ELEMENT_DESC uinteger_input_description();

	Raycaster t3d_raycaster;

protected:
	
	ID3D11Texture3D * tex_3D;
};

