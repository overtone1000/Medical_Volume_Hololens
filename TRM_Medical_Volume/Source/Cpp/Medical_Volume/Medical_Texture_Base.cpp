#include "pch.h"
#include "Medical_Texture_Base.h"



Medical_Texture_Base::Medical_Texture_Base(ID3D11Device * dev)
{
	TRM::Output::debug("Initializing Medical_Texture.");
	this->dev = dev;
	texture_resourceview = nullptr;
	windowbuffer = nullptr;
}


Medical_Texture_Base::~Medical_Texture_Base()
{
	this->ReleaseResources();
}

bool Medical_Texture_Base::default_windows()
{
	bufferdata.WindowCenter = default_window_center;
	bufferdata.WindowWidth = default_window_width;
	return update_buffer();
}

bool Medical_Texture_Base::update_buffer()
{

	//The commented out lines were messing up summation raycasting.
	//if (bufferdata.WindowCenter < bufferdata.min_value) { bufferdata.WindowCenter = bufferdata.min_value; }
	//else if (bufferdata.WindowCenter > bufferdata.max_value) { bufferdata.WindowCenter = bufferdata.max_value; }

	if (bufferdata.WindowWidth < 0) { bufferdata.WindowWidth = 0; }
	//else if (bufferdata.WindowWidth >(bufferdata.max_value - bufferdata.min_value)) { bufferdata.WindowWidth = bufferdata.max_value - bufferdata.min_value; }

	D3D11_BUFFER_DESC pDesc;
	pDesc.Usage = D3D11_USAGE_IMMUTABLE;
	pDesc.ByteWidth = sizeof(bufferdata);
	pDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	pDesc.CPUAccessFlags = 0;
	pDesc.MiscFlags = 0;
	pDesc.StructureByteStride = 0;

	D3D11_SUBRESOURCE_DATA pInitialData;
	pInitialData.SysMemPitch = 0;
	pInitialData.SysMemSlicePitch = 0;
	pInitialData.pSysMem = &bufferdata;

	ID3D11Buffer* oldbuff = windowbuffer;

	TRM::Output::debug("Creating window buffer. C:" + TRM::Strings::tostring(bufferdata.WindowCenter) + ", W:" + TRM::Strings::tostring(bufferdata.WindowWidth));
	HRESULT res = dev->CreateBuffer(&pDesc, &pInitialData, &windowbuffer);
	if (res != 0)
	{
		TRM::Output::debug("Error: Problem with buffer creation");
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
			TRM::Output::debug("Release error" + TRM::Strings::tostring(e));
		}
	}

	oldbuff = nullptr;

	return true;
}
bool Medical_Texture_Base::update_windows(float WindowCenter, float WindowWidth)
{
	bufferdata.WindowCenter = WindowCenter;
	bufferdata.WindowWidth = WindowWidth;
	return update_buffer();
}

bool Medical_Texture_Base::update_windows_delta(float WindowCenter_delta, float WindowWidth_delta)
{
	bufferdata.WindowCenter += WindowCenter_delta;
	bufferdata.WindowWidth += WindowWidth_delta;
	return update_buffer();
}

ID3D11ShaderResourceView * Medical_Texture_Base::get_textureview_p()
{
	return texture_resourceview;
}
bool Medical_Texture_Base::update_isosurface_value(float isosurface_value)
{
	bufferdata.isosurface_value=isosurface_value;
	return update_buffer();
}
bool Medical_Texture_Base::update_maxmin_level_count(unsigned int maxmin_level_count)
{
	bufferdata.maxmin_level_count = maxmin_level_count;
	return update_buffer();
}
void Medical_Texture_Base::set_minmax(float minimum, float maximum)
{
	bufferdata.min_value = minimum;
	bufferdata.max_value = maximum;
}
float Medical_Texture_Base::get_minimum_value()
{
	return bufferdata.min_value;
}
float Medical_Texture_Base::get_maximum_value()
{
	return bufferdata.max_value;
}
ID3D11ShaderResourceView ** Medical_Texture_Base::get_textureview_pp()
{
	return &texture_resourceview;
}
ID3D11Buffer * Medical_Texture_Base::get_windowbuffer()
{
	//ID3D11Buffer * retval = windowbuffer;
	return windowbuffer;
}

ID3D11Buffer ** Medical_Texture_Base::get_windowbuffer_pp()
{
	//ID3D11Buffer* buf[1];
	//buf[0] = get_windowbuffer();
	return &windowbuffer;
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
			TRM::Output::debug("Release error." + TRM::Strings::tostring(e));
		}
	}

	if (windowbuffer != nullptr) {
		try
		{
			windowbuffer->Release();
			windowbuffer = nullptr;
		}
		catch (int e)
		{
			TRM::Output::debug("Release error." + TRM::Strings::tostring(e));
		}
	}
}