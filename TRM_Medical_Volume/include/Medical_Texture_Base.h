#pragma once

//C++ includes
#include <iostream>
#include <fstream>
#include <string>

//D3D includes
#include <d3d11.h>

//TRM includes
#include "TRM_utils.h"

class Medical_Texture_Base
{
public:
	Medical_Texture_Base(ID3D11Device * dev);
	~Medical_Texture_Base();
	bool default_windows();
	bool update_window(float WindowCenter, float WindowWidth, float isosurface_value);
	ID3D11ShaderResourceView** get_textureview_pp();
	ID3D11ShaderResourceView* get_textureview_p();
	ID3D11Buffer* get_windowbuffer();
	ID3D11Buffer** get_windowbuffer_pp();
	void ReleaseResources();
	void ReleaseData();
	virtual bool CreateTexture() = 0;
	
protected:
	ID3D11Device * dev;
	ID3D11ShaderResourceView * texture_resourceview;
	ID3D11Buffer * windowbuffer[1];
	float default_window_center = 0;
	float default_window_width = 0;
};

