#include "pch.h"
#include "Medical_Texture_Base.h"



Medical_Texture_Base::Medical_Texture_Base(ID3D11Device * dev)
{
	TRM_utils::debug("Initializing Medical_Texture.");
	this->dev = dev;
	texture_resourceview = nullptr;
	windowbuffer[0] = nullptr;
}


Medical_Texture_Base::~Medical_Texture_Base()
{
	this->ReleaseResources();
}

bool Medical_Texture_Base::default_windows()
{
	return update_window(default_window_center, default_window_width,0);
}

bool Medical_Texture_Base::update_window(float WindowCenter, float WindowWidth, float isosurface_value)
{
	D3D11_BUFFER_DESC pDesc;
	pDesc.Usage = D3D11_USAGE_DYNAMIC;
	pDesc.ByteWidth = 4 * 4; //Size must be a multiple of 16 for floats
	pDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	pDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	pDesc.MiscFlags = 0;
	pDesc.StructureByteStride = 0;

	float windowarray[4];
	windowarray[0] = WindowCenter;
	windowarray[1] = WindowWidth;
	windowarray[2] = isosurface_value;
	windowarray[3] = 0.0F;

	D3D11_SUBRESOURCE_DATA pInitialData;
	pInitialData.SysMemPitch = 0;
	pInitialData.SysMemSlicePitch = 0;
	pInitialData.pSysMem = &windowarray;

	ID3D11Buffer* oldbuff = windowbuffer[0];

	TRM_utils::debug("Creating window buffer.");
	HRESULT res = dev->CreateBuffer(&pDesc, &pInitialData, &windowbuffer[0]);
	if (res != 0)
	{
		TRM_utils::debug("Error: Problem with buffer creation");
		return false;
	}

	if (oldbuff != nullptr && oldbuff != NULL) {
		try
		{
			oldbuff->Release();
			//delete oldbuff; //This was throwing an error on the UWP
		}
		catch (int e)
		{
			TRM_utils::debug("Release error" + TRM_utils::tostring(e));
		}
	}

	oldbuff = nullptr;

	return true;
}
ID3D11ShaderResourceView * Medical_Texture_Base::get_textureview_p()
{
	return texture_resourceview;
}
ID3D11ShaderResourceView ** Medical_Texture_Base::get_textureview_pp()
{
	return &texture_resourceview;
}
ID3D11Buffer * Medical_Texture_Base::get_windowbuffer()
{
	//ID3D11Buffer * retval = windowbuffer;
	return windowbuffer[0];
}

ID3D11Buffer ** Medical_Texture_Base::get_windowbuffer_pp()
{
	//ID3D11Buffer* buf[1];
	//buf[0] = get_windowbuffer();
	return windowbuffer;
}

void Medical_Texture_Base::ReleaseResources()
{
	if (this == nullptr) { return; }
	if (texture_resourceview != nullptr) {
		try
		{
			texture_resourceview->Release();
			texture_resourceview = nullptr;
		}
		catch (int e)
		{
			TRM_utils::debug("Release error." + TRM_utils::tostring(e));
		}
	}

	if (windowbuffer[0] != nullptr) {
		try
		{
			windowbuffer[0]->Release();
			windowbuffer[0] = nullptr;
		}
		catch (int e)
		{
			TRM_utils::debug("Release error." + TRM_utils::tostring(e));
		}
	}
}