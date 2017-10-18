#include "pch.h"
#include "Medical_Texture3D.h"

Medical_Texture3D::Medical_Texture3D(ID3D11Device * dev) :Medical_Texture_Base(dev)
{
	tex_3D = nullptr;
}

Medical_Texture3D::~Medical_Texture3D()
{
	ReleaseResources();
	ReleaseData();
}

void Medical_Texture3D::ReleaseData()
{
	volumedata.Release();
}

void Medical_Texture3D::ReleaseResources()
{
	if (this == nullptr) { return; }
	Medical_Texture_Base::ReleaseResources();
	if (tex_3D != nullptr)
	{
		try
		{
			tex_3D->Release();
			tex_3D = nullptr;
		}
		catch (int e)
		{
			TRM_utils::debug("Release error." + TRM_utils::tostring(e));
		}
	}
	if (texture_resourceview != nullptr)
	{
		texture_resourceview->Release();
		texture_resourceview = nullptr;
	}
	t3d_raycaster.Release();
	//ReleaseData(); //DON'T RELEASE DATA HERE, this needs to be done before texture creation!
}

ID3D11Texture3D * Medical_Texture3D::get_texture()
{
	ID3D11Texture3D * retval = tex_3D;
	return retval;
}

void Medical_Texture3D::initialize_to_placeholder()
{
	volumedata.width = 13;
	volumedata.height = 13;

	float H = 100000.0F;
	float L = -100000.0F;
	volumedata.data = new float[13 * 13]{
		H,H,H,H,H,H,H,H,H,H,H,H,H,
		H,L,L,L,L,L,H,H,L,L,L,H,H,
		H,L,H,H,H,L,H,H,L,H,L,H,H,
		H,L,H,L,H,L,H,H,L,L,L,H,H,
		H,L,H,H,H,L,H,H,L,L,H,H,H,
		H,L,L,L,L,L,H,H,L,H,L,H,H,
		H,H,H,H,H,H,H,H,H,H,H,H,H,
		H,H,L,H,H,H,H,H,L,L,L,H,H,
		H,H,L,H,H,H,H,L,H,L,H,L,H,
		H,H,L,H,H,H,H,L,L,H,L,L,H,
		H,H,L,H,H,H,H,L,H,L,H,L,H,
		H,H,L,L,L,L,H,H,L,L,L,H,H,
		H,H,H,H,H,H,H,H,H,H,H,H,H
	};
}

const D3D11_INPUT_ELEMENT_DESC Medical_Texture3D::vertex_input_description()
{
	D3D11_INPUT_ELEMENT_DESC retval;
	retval.SemanticName = "POSITION";
	retval.SemanticIndex = 0;
	retval.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	retval.InputSlot = 0;
	retval.AlignedByteOffset = 0;
	retval.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	retval.InstanceDataStepRate = 0;
	return retval;
}

const D3D11_INPUT_ELEMENT_DESC Medical_Texture3D::texture_input_description()
{
	D3D11_INPUT_ELEMENT_DESC retval;
	retval.SemanticName = "TEXCOORD";
	retval.SemanticIndex = 0;
	retval.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	retval.InputSlot = 0;
	retval.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	retval.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	retval.InstanceDataStepRate = 0;
	return retval;
}

const D3D11_INPUT_ELEMENT_DESC Medical_Texture3D::color_input_description()
{
	D3D11_INPUT_ELEMENT_DESC retval;
	retval.SemanticName = "COLOR";
	retval.SemanticIndex = 0;
	retval.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	retval.InputSlot = 0;
	retval.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	retval.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	retval.InstanceDataStepRate = 0;
	return retval;
}

const D3D11_INPUT_ELEMENT_DESC Medical_Texture3D::normal_input_description()
{
	D3D11_INPUT_ELEMENT_DESC retval;
	retval.SemanticName = "NORMAL";
	retval.SemanticIndex = 0;
	retval.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	retval.InputSlot = 0;
	retval.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	retval.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	retval.InstanceDataStepRate = 0;
	return retval;
}

const D3D11_INPUT_ELEMENT_DESC Medical_Texture3D::uinteger_input_description()
{
	D3D11_INPUT_ELEMENT_DESC retval;
	retval.SemanticName = "TEXCOORD";
	retval.SemanticIndex = 1;
	retval.Format = DXGI_FORMAT_R32_UINT;
	retval.InputSlot = 0;
	retval.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	retval.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	retval.InstanceDataStepRate = 0;
	return retval;
}

bool Medical_Texture3D::CreateTexture()
{
	ReleaseResources();

	D3D11_TEXTURE3D_DESC pDesc;
	pDesc.Width = volumedata.width;
	pDesc.Height = volumedata.height;
	pDesc.Depth = volumedata.depth;
	pDesc.MipLevels = 1;
	pDesc.Format = DXGI_FORMAT_R32_FLOAT;
	pDesc.Usage = D3D11_USAGE_IMMUTABLE;
	pDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc.CPUAccessFlags = 0; //0 for no access
	pDesc.MiscFlags = 0; //was 0 in old program


						 /*
						 UINT bytespervoxel = data.pixelsize; //not very elegant, may need to make image_data a class?
						 UINT row_byte_pitch = data.width*bytespervoxel;
						 UINT imagepitch = data.width*data.height*bytespervoxel;
						 */

						 //For immutable resources, pInitialData must be populated.
	D3D11_SUBRESOURCE_DATA pInitialData[1];
	pInitialData[0].SysMemPitch = volumedata.row_byte_pitch();
	pInitialData[0].SysMemSlicePitch = volumedata.slice_byte_pitch();

	//Set the pointer for the D3D11_SUBRESOURCE_DATA to the pixel data
	pInitialData[0].pSysMem = volumedata.data;

	//This is a good idea but takes too long on big studies. 37 seconds in one attempt. Maybe try
	//doing this when the vol file is created.
	/*
	TRM_utils::debug("Calculating study mean and standard deviation.");
	int start_time = TRM_utils::millis();

	double mean=0;
	double std_dev=0;
	for (int n = 0; n < (int)volumedata.voxels(); n++)
	{
	mean += (double)volumedata.data[n];
	}
	mean /= volumedata.voxels();
	for (int n = 0; n < (int)volumedata.voxels(); n++)
	{
	std_dev += (double)(pow(volumedata.data[n] - mean, 2));
	}
	std_dev /= volumedata.voxels();
	std_dev = pow(std_dev, 0.5);

	this->default_window_center = (float)mean;
	this->default_window_width = (float)std_dev * 4.0f;

	int stop_time = TRM_utils::millis();
	TRM_utils::debug("Calculation took " + TRM_utils::tostring(stop_time - start_time) + " ms.");
	TRM_utils::debug("Default window center " + TRM_utils::tostring(default_window_center) + " width " + TRM_utils::tostring(default_window_width));
	*/

	/*
	for (int n = 0; n < volumedata.height*volumedata.width*volumedata.depth; n++)
	{
	TRM_utils::debug("Pixel " + TRM_utils::tostring(n) + " = " + TRM_utils::tostring(volumedata.data[n]));
	}
	*/

	//Create the Texture3D resource
	TRM_utils::debug("Creating Texture3D");
	HRESULT res = dev->CreateTexture3D(&pDesc, pInitialData, &tex_3D);
	if (res != 0)
	{
		TRM_utils::debug("Error: Problem with texture 3D creation");
		return false;
	}

	// Setup the shader resource view description.
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = pDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
	srvDesc.Texture3D.MostDetailedMip = 0;
	srvDesc.Texture3D.MipLevels = -1;

	// Create the shader resource view for the texture.
	TRM_utils::debug("Creating Texture3D resource view");
	res = dev->CreateShaderResourceView(tex_3D, &srvDesc, &texture_resourceview);
	if (res != 0)
	{
		TRM_utils::debug("Error: Problem with texture 3D resource view creation");
		return false;
	}

	//double center;
	//double width;
	//MR
	//center = 1007;
	//width = 1830;

	//CT default
	//center = 35;
	//width = 350;

	this->default_window_center = 35;
	this->default_window_width = 350;

	//update_buffer((float)center, (float)width);
	default_windows();

	TRM_utils::debug("Texture3D Creation successful");

	return true;
}