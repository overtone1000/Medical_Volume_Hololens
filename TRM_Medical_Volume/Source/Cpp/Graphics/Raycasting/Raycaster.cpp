#include "Raycaster.h"

Raycaster::Raycaster()
{
}

Raycaster::~Raycaster()
{
	this->ReleaseResources();
}

void Raycaster::ReleaseResources()
{
	readytorender_flag = false;
	bufferscreated_flag = false;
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

void Raycaster::UpdateRaycastingBuffers(ID3D11Device* dev)
{
	//context->UpdateSubresource(addresses, 0, nullptr, addresses_data.data(), 0, 0);
	//context->UpdateSubresource(volume_minmax, 0, nullptr, minmax_data.data(), 0, 0);
	//context->UpdateSubresource(skips, 0, nullptr, skips_data.data(), 0, 0);

	if (!bufferscreated_flag)
	{
		TRM::Output::console("Raycasting buffers not yet created. Waiting to create resource views.");
		readytorender_flag = false;
		return;
	}

	HRESULT d4 = dev->CreateShaderResourceView(addresses, &address_view_desc, &(addresses_view));
	HRESULT d5 = dev->CreateShaderResourceView(volume_minmax, &volume_minmax_view_desc, &(volume_minmax_view));
	HRESULT d6 = dev->CreateShaderResourceView(skips, &skips_view_desc, &(skips_view));
	addresses_view_pp = &addresses_view;
	volume_minmax_view_pp = &volume_minmax_view;
	skips_view_pp = &skips_view;
	//HRESULT d4 = dev->CreateShaderResourceView(addresses, nullptr, &(addresses_view));
	//HRESULT d5 = dev->CreateShaderResourceView(volume_minmax, nullptr, &(volume_minmax_view));
	//HRESULT d6 = dev->CreateShaderResourceView(skips, nullptr, &(skips_view));

	if (d4 != S_OK || d5 != S_OK || d6 != S_OK)
	{
		TRM::Output::console("Error in raycasting optimization buffer resourceview creation.");
		readytorender_flag = false;
	}
	else
	{
		readytorender_flag = true;
	}
}

void Raycaster::addminmaxlevel_from_volumedata(Data_3D<float>* data, unsigned int cube_voxel_width)
{
	TRM::Output::console("Filling base minmaxlevel");
	address current_address;
	minmax current_minmax;
	std::vector<skip> current_skips;
	skip current_skip;

	current_address.volume_minmax_start = minmax_data.size();
	current_address.skips_start = current_skips.size();

	current_address.counts[0] = (data->width - 1);
	current_address.counts[1] = (data->height - 1);
	current_address.counts[2] = (data->depth - 1);

	current_address.slice_pitch = current_address.counts[0]*current_address.counts[1];
	//AddChild this address to addresses_data
	addresses_data.push_back(current_address);

	for (unsigned int n = 0; n < current_address.counts[0]; n++)
	{
		current_skip.relative=(n);
		current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (data->width - 1);//The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
	current_skips.push_back(current_skip);
	for (unsigned int n = 0; n < current_address.counts[1]; n++)
	{
		current_skip.relative = (n);
		current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (data->height - 1);//The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
	current_skips.push_back(current_skip);
	for (unsigned int n = 0; n < current_address.counts[2]; n++)
	{
		current_skip.relative = (n);
		current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (data->depth - 1);//The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = current_skip.relative; //For the base layer, these are the same.
	current_skips.push_back(current_skip);
														 //AddChild these skips to skips_data
	skips_data.reserve(skips_data.size() + current_skips.size());
	for (auto i = current_skips.begin(); i != current_skips.end(); i++)
	{
		skips_data.push_back(*i);
	}

	minmax_data.reserve(minmax_data.size() + current_address.counts[0]*current_address.counts[1]*current_address.counts[2]);

	unsigned int base_daughter_voxel[3];
	unsigned int current_daughter_n;
	float current_daughter_value;
	int max_dx;
	int max_dy;
	int max_dz;

	for (unsigned int z = 0; z < current_address.counts[2]; z++)
	{
		TRM::Output::console("     Slice " + TRM::Strings::tostring(z + 1) + " of " + TRM::Strings::tostring(current_address.counts[2]));
		base_daughter_voxel[2] = current_skips[(current_address.counts[0] + 1) + (current_address.counts[1] + 1) + z].relative;
		if (base_daughter_voxel[2] >= data->depth - (cube_voxel_width - 1))
		{
			max_dz = 0;
		}
		else
		{
			max_dz = cube_voxel_width-1;
		}
		for (unsigned int y = 0; y < current_address.counts[1]; y++)
		{
			base_daughter_voxel[1] = current_skips[(current_address.counts[0] + 1) + y].relative;
			if (base_daughter_voxel[1] >= data->height - (cube_voxel_width - 1))
			{
				max_dy = 0;
			}
			else
			{
				max_dy = cube_voxel_width - 1;
			}
			for (unsigned int x = 0; x < current_address.counts[0]; x++)
			{
				base_daughter_voxel[0] = current_skips[x].relative;
				if (base_daughter_voxel[0] >= data->width - (cube_voxel_width - 1))
				{
					max_dx = 0;
				}
				else
				{
					max_dx = cube_voxel_width - 1;
				}
				current_minmax.max = -FLT_MAX;
				current_minmax.min = FLT_MAX;
				for (unsigned int dz = 0; dz <= max_dz; dz++)
				{
					for (unsigned int dy = 0; dy <= max_dy; dy++)
					{
						for (unsigned int dx = 0; dx <= max_dx; dx++)
						{
							current_daughter_n = base_daughter_voxel[0] + dx;
							current_daughter_n += (base_daughter_voxel[1] + dy)*data->width;
							current_daughter_n += (base_daughter_voxel[2] + dz)*data->width*data->height;

							current_daughter_value = data->data[current_daughter_n];
							if (current_daughter_value > current_minmax.max) { current_minmax.max = current_daughter_value; }
							if (current_daughter_value < current_minmax.min) { current_minmax.min = current_daughter_value; }
						}
					}
				}
				//AddChild the current minmax to the vector
				minmax_data.push_back(current_minmax);
			}
		}
	}
}

void Raycaster::addminmaxlevel_from_minmaxlevel()
{
	TRM::Output::console("Filling minmaxlevel " + TRM::Strings::tostring(addresses_data.size()));
	address current_address;
	minmax current_minmax;
	std::vector<skip> current_skips;
	skip current_skip;

	address last_address = addresses_data.back();

	current_address.volume_minmax_start = minmax_data.size();
	current_address.skips_start = skips_data.size();

	//Define the counts in each direction. Adding the modulo with a divide by 2 is just like rounding up.
	//Subtract one since we are interested in cubes here
	current_address.counts[0] = last_address.counts[0] / 2 + last_address.counts[0] % 2;
	current_address.counts[1] = last_address.counts[1] / 2 + last_address.counts[1] % 2;
	current_address.counts[2] = last_address.counts[2] / 2 + last_address.counts[2] % 2;

	current_address.slice_pitch = current_address.counts[0]*current_address.counts[1];

	//AddChild this address to addresses_data
	addresses_data.push_back(current_address);

	unsigned int last_level_index = addresses_data.size() - 2;

	//This will work for the other MIPMAP levels, but not for the first one

	for (unsigned int n = 0; n < current_address.counts[0]; n++)
	{
		current_skip.relative=(n * 2);
		current_skip.absolute = get_skip(last_level_index,0,current_skip.relative).absolute;
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (last_address.counts[0]); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = get_skip(last_level_index, 0, current_skip.relative).absolute;
	current_skips.push_back(current_skip);
	for (unsigned int n = 0; n < current_address.counts[1]; n++)
	{
		current_skip.relative = (n * 2);
		current_skip.absolute = get_skip(last_level_index, 1, current_skip.relative).absolute;
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (last_address.counts[1]); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = get_skip(last_level_index, 1, current_skip.relative).absolute;
	current_skips.push_back(current_skip);
	for (unsigned int n = 0; n < current_address.counts[2]; n++)
	{
		current_skip.relative = (n * 2);
		current_skip.absolute = get_skip(last_level_index, 2, current_skip.relative).absolute;
		current_skips.push_back(current_skip);
	}
	current_skip.relative = (last_address.counts[2]); //The last one in skips is always the dimension-1. skips is one bigger than the counts because it accounts for the outsides
	current_skip.absolute = get_skip(last_level_index, 2, current_skip.relative).absolute;
	current_skips.push_back(current_skip);

												   //AddChild these skips to skips_data
	skips_data.reserve(skips_data.size() + current_skips.size());
	for (auto i = current_skips.begin(); i != current_skips.end(); i++)
	{
		skips_data.push_back(*i);
	}

	//Okay, need to fill the minmax_data appropriately here
	TRM::Output::console("Filling minmax data.");

	minmax_data.reserve(minmax_data.size() + current_address.counts[0]*current_address.counts[1]*current_address.counts[2]);

	unsigned int base_daughter_voxel[3];
	unsigned int current_daughter_n;
	float current_daughter_value;
	int max_dx;
	int max_dy;
	int max_dz;

	for (unsigned int z = 0; z < current_address.counts[2]; z++)
	{
		TRM::Output::console("     Slice " + TRM::Strings::tostring(z + 1) + " of " + TRM::Strings::tostring(current_address.counts[2]));
		base_daughter_voxel[2] = current_skips[(current_address.counts[0] + 1) + (current_address.counts[1] + 1) + z].relative;
		if (base_daughter_voxel[2] == last_address.counts[2] - 1)
		{
			max_dz = 0;
		}
		else
		{
			max_dz = 1;
		}
		for (unsigned int y = 0; y < current_address.counts[1]; y++)
		{
			base_daughter_voxel[1] = current_skips[(current_address.counts[0] + 1) + y].relative;
			if (base_daughter_voxel[1] == last_address.counts[1] - 1)
			{
				max_dy = 0;
			}
			else
			{
				max_dy = 1;
			}
			for (unsigned int x = 0; x < current_address.counts[0]; x++)
			{
				base_daughter_voxel[0] = current_skips[x].relative;
				if (base_daughter_voxel[0] == last_address.counts[0] - 1)
				{
					max_dx = 0;
				}
				else
				{
					max_dx = 1;
				}
				current_minmax.max = -FLT_MAX;
				current_minmax.min = FLT_MAX;
				for (unsigned int dz = 0; dz <= max_dz; dz++)
				{
					for (unsigned int dy = 0; dy <= max_dy; dy++)
					{
						for (unsigned int dx = 0; dx <= max_dx; dx++)
						{
							current_daughter_n = base_daughter_voxel[0] + dx;
							current_daughter_n += (base_daughter_voxel[1] + dy)*last_address.counts[0];
							current_daughter_n += (base_daughter_voxel[2] + dz)*last_address.slice_pitch;

							int index = last_address.volume_minmax_start + current_daughter_n;
							if (index >= minmax_data.size())
							{
								TRM::Output::console("Incorrect index.");
							}

							minmax current_daughter_minmax = minmax_data[index];
							if (current_daughter_minmax.max > current_minmax.max) { current_minmax.max = current_daughter_minmax.max; }
							if (current_daughter_minmax.min < current_minmax.min) { current_minmax.min = current_daughter_minmax.min; }
						}
					}
				}
				//AddChild the current minmax to the vector
				minmax_data.push_back(current_minmax);
			}
		}
	}
}

Raycaster::skip Raycaster::get_skip(unsigned int level, unsigned int dimension, unsigned int index)
{
	skip retval;
	address a = addresses_data[level];
	unsigned int skips_index = a.skips_start;
	switch (dimension)
	{
	case 2:
		skips_index += a.counts[1] + 1 + a.counts[0] + 1 + index;
		break;
	case 1:
		skips_index += a.counts[0] + 1 + index;
		break;
	case 0:
		skips_index += index;
		break;
	default:
		TRM::Output::debug("Illegal dimension.");
		index = 0;
		break;
	}
	return skips_data[skips_index];
}

bool Raycaster::CreateRaycastingBuffers(ID3D11Device* dev)
{
	TRM::Output::console("Creating Raycasting Buffers");

	//Clear the buffers
	this->ReleaseResources();

	TRM::Output::console("Creating buffer descriptions.");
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
	skips_description.ByteWidth = skips_data.size() * sizeof(skip);
	skips_description.StructureByteStride = sizeof(skip);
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

	ID3D11Buffer** raycasting_buffer_pp = &(addresses);
	ID3D11Buffer** minmax_buffer_pp = &(volume_minmax);
	ID3D11Buffer** skips_buffer_pp = &(skips);

	//TRM::Output::console("Creating buffers.");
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
		TRM::Output::console("Error in raycasting optimization buffer creation.");
		return false;
	}

	TRM::Output::console("Creating resource view descriptions.");

	ZeroMemory(&address_view_desc, sizeof(address_view_desc));
	address_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	address_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	address_view_desc.Buffer.ElementWidth = sizeof(address);
	address_view_desc.Buffer.NumElements = addresses_data.size();
	address_view_desc.Buffer.ElementOffset = 0;


	ZeroMemory(&volume_minmax_view_desc, sizeof(volume_minmax_view_desc));
	volume_minmax_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	volume_minmax_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	volume_minmax_view_desc.Buffer.ElementWidth = sizeof(minmax);// minmax_data.size();
	volume_minmax_view_desc.Buffer.NumElements = minmax_data.size();
	volume_minmax_view_desc.Buffer.ElementOffset = 0;


	ZeroMemory(&skips_view_desc, sizeof(skips_view_desc));
	skips_view_desc.Format = DXGI_FORMAT_UNKNOWN;
	skips_view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	skips_view_desc.Buffer.ElementWidth = sizeof(skip);
	skips_view_desc.Buffer.NumElements = skips_data.size();
	skips_view_desc.Buffer.ElementOffset = 0;

	bufferscreated_flag = true;

	return true;
}

bool Raycaster::BuildRaycastingData(Data_3D<float>* data)
{
	//Clear the data
	addresses_data.clear();
	minmax_data.clear();
	skips_data.clear();

	//Initialize_Components from the volume_data
	addminmaxlevel_from_volumedata(data,2);

	//Drill all the way down to the 1x1x1 maxmin level
	//The cost of the last levels in memory is low, and the performance benefit to memory usage ratio is probably the same
	while (addresses_data.back().counts[0] > 1 || addresses_data.back().counts[1] > 1 || addresses_data.back().counts[2] > 1)
	{
		addminmaxlevel_from_minmaxlevel();
	}
	this->maxmin_level_count = addresses_data.size();

	return true;
}

bool Raycaster::LoadRaycastingData_empty()
{
	addresses_data.clear();
	minmax_data.clear();
	skips_data.clear();

	TRM::Output::console("Skipping raycasting data loading.");
	addresses_data.push_back(address());
	minmax_data.push_back(minmax());
	skips_data.push_back(skip());
	return true;
}


bool Raycaster::LoadRaycastingData_fromfile(std::string storagefilename)
{
	TRM::Output::console("Loading raycasting data from file.");

	addresses_data.clear();
	minmax_data.clear();
	skips_data.clear();

	std::ifstream file;

	//Open in binary mode (no character type processing such as newline)
	file.open(storagefilename, std::ios::binary);

	TRM::Output::console("Reading level count.");
	file.read((char*)&maxmin_level_count, sizeof(maxmin_level_count));

	TRM::Output::console(TRM::Strings::tostring(maxmin_level_count) + " levels.");
	TRM::Output::console("Resizing address_data vector.");
	addresses_data.resize(maxmin_level_count);
	TRM::Output::console("Reading address data.");
	file.read((char*)addresses_data.data(), addresses_data.size() * sizeof(address));

	unsigned int minmax_size;
	unsigned int skips_size;
	
	address last_ad = addresses_data.back();
	minmax_size = last_ad.volume_minmax_start  + last_ad.counts[0]*last_ad.counts[1]*last_ad.counts[2];
	skips_size = last_ad.skips_start + (last_ad.counts[0] + 1) + (last_ad.counts[1] + 1) + (last_ad.counts[2] + 1);
	TRM::Output::console(TRM::Strings::tostring(minmax_size) + " minmax elements.");
	TRM::Output::console(TRM::Strings::tostring(skips_size) + " skips elements.");

	TRM::Output::console("Resizing minmax_data vector.");
	minmax_data.resize(minmax_size);
	TRM::Output::console("Resizing skips_data vector.");
	skips_data.resize(skips_size);

	TRM::Output::console("Reading minmax data.");
	file.read((char*)minmax_data.data(), minmax_size*sizeof(minmax));
	TRM::Output::console("Reading skips data.");
	file.read((char*)skips_data.data(), skips_size*sizeof(skip));

	file.close();

	TRM::Output::console("Finished loading raycasting data from file.");

	return true;
}

bool Raycaster::SaveRaycastingData_tofile(std::string storagefilename)
{
	TRM::Output::console("Saving raycasting data to file.");

	std::ofstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(storagefilename.c_str()))
	{
		std::remove(storagefilename.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(storagefilename, std::ios::binary);

	file.write((char*)&maxmin_level_count, sizeof(maxmin_level_count));
	TRM::Output::console("Writing address data, " + TRM::Strings::tostring(addresses_data.size()) + " address elements.");
	file.write((char*)addresses_data.data(), addresses_data.size() * sizeof(address));
	TRM::Output::console("Writing minmax data, " + TRM::Strings::tostring(minmax_data.size()) + " minmax elements.");
	file.write((char*)minmax_data.data(), minmax_data.size() * sizeof(minmax));
	TRM::Output::console("Writing skips data, " + TRM::Strings::tostring(skips_data.size()) + " skips elements.");
	file.write((char*)skips_data.data(), skips_data.size() * sizeof(skip));
	
	file.close();

	TRM::Output::console("Finished saving raycasting data to file.");

	return true;
}

unsigned int Raycaster::MaxMinLevelCount()
{
	return maxmin_level_count;
}

ID3D11ShaderResourceView ** Raycaster::get_addresses_view_pp()
{
	return addresses_view_pp;
}

ID3D11ShaderResourceView ** Raycaster::get_volume_minmax_view_pp()
{
	return volume_minmax_view_pp;
}

ID3D11ShaderResourceView ** Raycaster::get_skips_view_pp()
{
	return skips_view_pp;
}

bool Raycaster::ResourceviewsReady()
{
	return readytorender_flag;
}

