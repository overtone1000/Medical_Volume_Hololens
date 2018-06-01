#pragma once

//C++ includes
#include <iostream>
#include <fstream>
#include <string>

//TRM includes
#include "..\Common\TRM_utils.h"

//D3D includes
#include <d3d11.h> //always include after Winsock2 (in this case, included by TRM_utils.h)

class Medical_Texture_Base
{
public:
	Medical_Texture_Base(ID3D11Device * dev);
	~Medical_Texture_Base();
	bool default_windows();
	bool update_buffer();
	bool update_windows(float WindowCenter, float WindowWidth);
	bool update_windows_delta(float WindowCenter_delta, float WindowWidth_delta);
	bool update_isosurface_value(float isosurface_value);
	bool update_maxmin_level_count(unsigned int maxmin_level_count);
	void set_minmax(float minimum, float maximum);
	float get_minimum_value();
	float get_maximum_value();
	ID3D11ShaderResourceView** get_textureview_pp();
	ID3D11ShaderResourceView* get_textureview_p();
	ID3D11Buffer* get_windowbuffer();
	ID3D11Buffer** get_windowbuffer_pp();
	void ReleaseResources();
	virtual void ReleaseData() = 0;
	virtual bool CreateTexture() = 0;
	
protected:
	ID3D11Device * dev;
	ID3D11ShaderResourceView * texture_resourceview;
	ID3D11Buffer * windowbuffer;
	float default_window_center = 0;
	float default_window_width = 0;

#pragma pack 4
	struct Texture_BufferData
	{
		float WindowCenter;
		float WindowWidth;
		float isosurface_value;
		unsigned int maxmin_level_count;
		float min_value;
		float max_value;
		float padding[2];
	};
	static_assert((sizeof(Texture_BufferData) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	Texture_BufferData bufferdata;
};