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
	raycasting_buffers.Release();
	//ReleaseData(); //DON'T RELEASE DATA HERE, this needs to be done before texture creation!
}

ID3D11Texture3D * Medical_Texture3D::get_texture()
{
	ID3D11Texture3D * retval = tex_3D;
	return retval;
}

bool Medical_Texture3D::CreateTexture(bool raycasting_enabled)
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
	
	//update_window((float)center, (float)width);
	default_windows();

	TRM_utils::debug("Texture3D Creation successful");

	if (raycasting_enabled)
	{
		CreateRaycastingBuffers();
	}

	return true;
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

Medical_Texture3D::RayCastingOptimizationBuffers* Medical_Texture3D::get_raycasting_buffers()
{
	return &raycasting_buffers;
}

void Medical_Texture3D::UpdateRaycastingBuffers()
{
	//context->UpdateSubresource(this->raycasting_buffers.addresses, 0, nullptr, addresses_data.data(), 0, 0);
	//context->UpdateSubresource(this->raycasting_buffers.volume_minmax, 0, nullptr, minmax_data.data(), 0, 0);
	//context->UpdateSubresource(this->raycasting_buffers.skips, 0, nullptr, skips_data.data(), 0, 0);

	HRESULT d4 = dev->CreateShaderResourceView(this->raycasting_buffers.addresses, &raycasting_buffers.address_view_desc, &(this->raycasting_buffers.addresses_view));
	HRESULT d5 = dev->CreateShaderResourceView(this->raycasting_buffers.volume_minmax, &raycasting_buffers.volume_minmax_view_desc, &(this->raycasting_buffers.volume_minmax_view));
	HRESULT d6 = dev->CreateShaderResourceView(this->raycasting_buffers.skips, &raycasting_buffers.skips_view_desc, &(this->raycasting_buffers.skips_view));
	this->raycasting_buffers.addresses_view_pp = &this->raycasting_buffers.addresses_view;
	this->raycasting_buffers.volume_minmax_view_pp = &this->raycasting_buffers.volume_minmax_view;
	this->raycasting_buffers.skips_view_pp = &this->raycasting_buffers.skips_view;
	//HRESULT d4 = dev->CreateShaderResourceView(this->raycasting_buffers.addresses, nullptr, &(this->raycasting_buffers.addresses_view));
	//HRESULT d5 = dev->CreateShaderResourceView(this->raycasting_buffers.volume_minmax, nullptr, &(this->raycasting_buffers.volume_minmax_view));
	//HRESULT d6 = dev->CreateShaderResourceView(this->raycasting_buffers.skips, nullptr, &(this->raycasting_buffers.skips_view));

	if (d4 != S_OK || d5 != S_OK || d6 != S_OK)
	{
		TRM_utils::debug("Error in raycasting optimization buffer resourceview creation.");
	}
}


bool Medical_Texture3D::CreateTexture()
{
	return CreateTexture(false);
}

bool Medical_Texture3D::CreateRaycastingBuffers()
{
	TRM_utils::debug("Creating Raycasting Buffers");

	raycasting_buffers.Release();

	address current_address;
	minmax current_minmax;
	std::vector<unsigned int> current_skips;
	
	//Initialize from the volume_data
	current_address.volume_minmax_start = minmax_data.size();
	current_address.skips_start = current_skips.size();
	
	//This will work for the other MIPMAP levels, but not for the first one
	//Define the counts in each direction. Adding the modulo with a divide by 2 is just like rounding up.
	//Subtract one since we are interested in cubes here
	//current_address.x_count = (this->volumedata.width-1) / 2 + (this->volumedata.width-1) % 2;
	//current_address.y_count = (this->volumedata.height-1) / 2 + (this->volumedata.height-1) % 2;
	//current_address.z_count = (this->volumedata.depth-1) / 2 + (this->volumedata.depth-1) % 2;
	
	current_address.x_count = (this->volumedata.width - 1);
	current_address.y_count = (this->volumedata.height - 1);
	current_address.z_count = (this->volumedata.depth - 1);

	current_address.slice_pitch = current_address.x_count*current_address.y_count;
	//Add this address to addresses_data
	addresses_data.push_back(current_address);

	//This will work for the other MIPMAP levels, but not for the first one
	/*
	for (unsigned int n = 0; n < current_address.x_count; n++)
	{
		current_skips.push_back(n * 2);
	}
	current_skips.push_back(this->volumedata.width - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	for (unsigned int n = 0; n < current_address.y_count; n++)
	{
		current_skips.push_back(n * 2);
	}
	current_skips.push_back(this->volumedata.height - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	for (unsigned int n = 0; n < current_address.z_count; n++)
	{
		current_skips.push_back(n * 2);
	}
	current_skips.push_back(this->volumedata.depth - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	*/

	for (unsigned int n = 0; n < current_address.x_count; n++)
	{
		current_skips.push_back(n);
	}
	current_skips.push_back(this->volumedata.width - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	for (unsigned int n = 0; n < current_address.y_count; n++)
	{
	current_skips.push_back(n);
	}
	current_skips.push_back(this->volumedata.height - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	for (unsigned int n = 0; n < current_address.z_count; n++)
	{
	current_skips.push_back(n);
	}
	current_skips.push_back(this->volumedata.depth - 1); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides

	//Add these skips to skips_data
	skips_data.reserve(skips_data.size() + current_skips.size());
	for (auto i = current_skips.begin(); i != current_skips.end(); i++)
	{
		skips_data.push_back(*i);
	}

	//Okay, need to fill the minmax_data appropriately here
	TRM_utils::debug("Filling minmax data.");

	minmax_data.reserve(current_address.x_count*current_address.y_count*current_address.z_count);

	for (unsigned int z = 0; z < current_address.z_count; z++)
	{
		for (unsigned int y = 0; y < current_address.y_count; y++)
		{
			for (unsigned int x = 0; x < current_address.x_count; x++)
			{
				int base_daughter_n=0;
				base_daughter_n += current_skips[x];
				base_daughter_n += current_skips[(current_address.x_count + 1) + y]*volumedata.width;
				base_daughter_n += current_skips[(current_address.x_count + 1) + (current_address.y_count+1) + z] * volumedata.width*volumedata.height;
				current_minmax.max = volumedata.data[base_daughter_n];
				current_minmax.min = current_minmax.max;
				for (unsigned int dz = 0; dz <= 1; dz++)
				{
					for (unsigned int dy = 0; dy <= 1; dy++)
					{
						for (unsigned int dx = 0; dx <= 1; dx++)
						{
							int current_daughter_n = base_daughter_n;
							current_daughter_n += dx;
							current_daughter_n += dy*volumedata.width;
							current_daughter_n += dz*volumedata.width*volumedata.height;

							float current_daughter_value = volumedata.data[current_daughter_n];
							if (current_daughter_value > current_minmax.max) { current_minmax.max = current_daughter_value; }
							if (current_daughter_value < current_minmax.min) { current_minmax.min = current_daughter_value; }
						}
					}
				}
				//Add the current minmax to the vector
				minmax_data.push_back(current_minmax);
			}
		}
	}

	TRM_utils::debug("Creating buffer descriptions.");
	D3D11_BUFFER_DESC addresses_description;
	ZeroMemory(&addresses_description, sizeof(addresses_description));
	addresses_description.ByteWidth = addresses_data.size() * sizeof(address);
	addresses_description.StructureByteStride = sizeof(address);
	addresses_description.Usage = D3D11_USAGE::D3D11_USAGE_IMMUTABLE;
	addresses_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_SHADER_RESOURCE;
	addresses_description.MiscFlags = D3D11_RESOURCE_MISC_FLAG::D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	addresses_description.CPUAccessFlags = 0;

	D3D11_BUFFER_DESC minmax_description;
	ZeroMemory(&minmax_description, sizeof(minmax_description));
	minmax_description.ByteWidth = minmax_data.size() * sizeof(minmax);
	minmax_description.StructureByteStride = sizeof(minmax);
	minmax_description.Usage = D3D11_USAGE::D3D11_USAGE_IMMUTABLE;
	minmax_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_SHADER_RESOURCE;
	minmax_description.MiscFlags = D3D11_RESOURCE_MISC_FLAG::D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	minmax_description.CPUAccessFlags = 0;

	D3D11_BUFFER_DESC skips_description;
	ZeroMemory(&skips_description, sizeof(skips_description));
	skips_description.ByteWidth = skips_data.size() * sizeof(unsigned int);
	skips_description.StructureByteStride = sizeof(unsigned int);
	skips_description.Usage = D3D11_USAGE::D3D11_USAGE_IMMUTABLE;
	skips_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_SHADER_RESOURCE;
	skips_description.MiscFlags = D3D11_RESOURCE_MISC_FLAG::D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	skips_description.CPUAccessFlags = 0;

	address_sr_data.pSysMem = (const void*)addresses_data.data();
	address_sr_data.SysMemPitch = 0;
	address_sr_data.SysMemSlicePitch = 0;
	minmax_sr_data.pSysMem = (const void*)minmax_data.data();
	minmax_sr_data.SysMemPitch = 0;
	minmax_sr_data.SysMemSlicePitch = 0;
	skips_sr_data.pSysMem = (const void*)skips_data.data();
	skips_sr_data.SysMemPitch = 0;
	skips_sr_data.SysMemSlicePitch = 0;

	ID3D11Buffer** raycasting_buffer_pp = &(this->raycasting_buffers.addresses);
	ID3D11Buffer** minmax_buffer_pp = &(this->raycasting_buffers.volume_minmax);
	ID3D11Buffer** skips_buffer_pp = &(this->raycasting_buffers.skips);

	TRM_utils::debug("Creating buffers.");
	HRESULT d1 = dev->CreateBuffer(
		&addresses_description,
		&address_sr_data,
		raycasting_buffer_pp
	);

	HRESULT d2 = dev->CreateBuffer(
		&minmax_description,
		&minmax_sr_data,
		minmax_buffer_pp
	);

	HRESULT d3 = dev->CreateBuffer(
		&skips_description,
		&skips_sr_data,
		skips_buffer_pp
	);

	if (d1 != S_OK || d2 != S_OK || d3 != S_OK)
	{
		TRM_utils::debug("Error in raycasting optimization buffer creation.");
		return false;
	}

	TRM_utils::debug("Creating resource view descriptions.");

	ZeroMemory(&raycasting_buffers.address_view_desc, sizeof(raycasting_buffers.address_view_desc));
	raycasting_buffers.address_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	raycasting_buffers.address_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	raycasting_buffers.address_view_desc.Buffer.ElementWidth = sizeof(address);
	raycasting_buffers.address_view_desc.Buffer.NumElements = addresses_data.size();
	raycasting_buffers.address_view_desc.Buffer.ElementOffset = 0;


	ZeroMemory(&raycasting_buffers.volume_minmax_view_desc, sizeof(raycasting_buffers.volume_minmax_view_desc));
	raycasting_buffers.volume_minmax_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	raycasting_buffers.volume_minmax_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	raycasting_buffers.volume_minmax_view_desc.Buffer.ElementWidth = sizeof(minmax);// minmax_data.size();
	raycasting_buffers.volume_minmax_view_desc.Buffer.NumElements = minmax_data.size();
	raycasting_buffers.volume_minmax_view_desc.Buffer.ElementOffset = 0;


	ZeroMemory(&raycasting_buffers.skips_view_desc, sizeof(raycasting_buffers.skips_view_desc));
	raycasting_buffers.skips_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	raycasting_buffers.skips_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	raycasting_buffers.skips_view_desc.Buffer.ElementWidth = sizeof(unsigned int);
	raycasting_buffers.skips_view_desc.Buffer.NumElements = skips_data.size();
	raycasting_buffers.skips_view_desc.Buffer.ElementOffset = 0;

	return true;
}

void Medical_Texture3D::RayCastingOptimizationBuffers::Release()
{
	if (addresses != nullptr)
	{
		addresses->Release();
		addresses = nullptr;
	}
	if (addresses_view != nullptr)
	{
		addresses_view->Release();
		addresses_view = nullptr;
	}
	if (volume_minmax != nullptr)
	{
		volume_minmax->Release();
		volume_minmax = nullptr;
	}
	if (volume_minmax_view != nullptr)
	{
		volume_minmax_view->Release();
		volume_minmax_view = nullptr;
	}
	if (skips != nullptr)
	{
		skips->Release();
		skips = nullptr;
	}
	if (skips_view != nullptr)
	{
		skips_view->Release();
		skips_view = nullptr;
	}
}