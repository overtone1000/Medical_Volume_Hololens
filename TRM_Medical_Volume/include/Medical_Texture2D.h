#pragma once

#include "Medical_Texture_Base.h"
#include "Data_2D.h"

class Medical_Texture2D : public Medical_Texture_Base {
public:
	struct VertexPositionTex2D
	{
		DirectX::XMFLOAT2 pos;
		DirectX::XMFLOAT2 tex;
	};
	Medical_Texture2D(ID3D11Device * dev);
	~Medical_Texture2D();
	ID3D11Texture2D* get_texture();
	bool CreateTexture();
	Data_2D<float> imagedata;
	void initialize_to_placeholder();
	void ReleaseData();
	void ReleaseResources();
	static D3D11_INPUT_ELEMENT_DESC* inputelementdescription();
protected:
	ID3D11Texture2D * tex_2D;

};

