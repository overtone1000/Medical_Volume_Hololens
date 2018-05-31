#pragma once

#include "d3d11.h"
#include "..\..\Common\TRM_utils.h"
#include "..\..\Medical_Volume\Data_3D.h"

class Raycaster
{
public:
	Raycaster();
	~Raycaster();
	void ReleaseResources();
	void UpdateRaycastingBuffers(ID3D11Device* dev);
	bool CreateRaycastingBuffers(ID3D11Device* dev);
	bool BuildRaycastingData(Data_3D<float>* data);
	bool LoadRaycastingData_fromfile(std::string storagefilename);
	bool LoadRaycastingData_empty();
	bool SaveRaycastingData_tofile(std::string storagefilename);
	unsigned int MaxMinLevelCount();
	ID3D11ShaderResourceView** get_addresses_view_pp();
	ID3D11ShaderResourceView** get_volume_minmax_view_pp();
	ID3D11ShaderResourceView** get_skips_view_pp();
	bool ResourceviewsReady();
private:
	unsigned int maxmin_level_count; //use this instead of addresses_data.size(), as it may eventually be more economic to clear the arrays once the buffers have been created.
	ID3D11Buffer* addresses;
	ID3D11Buffer* volume_minmax;
	ID3D11Buffer* skips;
	D3D11_SHADER_RESOURCE_VIEW_DESC address_view_desc;
	D3D11_SHADER_RESOURCE_VIEW_DESC volume_minmax_view_desc;
	D3D11_SHADER_RESOURCE_VIEW_DESC skips_view_desc;
	ID3D11ShaderResourceView* addresses_view;
	ID3D11ShaderResourceView* volume_minmax_view;
	ID3D11ShaderResourceView* skips_view;
	ID3D11ShaderResourceView** addresses_view_pp;
	ID3D11ShaderResourceView** volume_minmax_view_pp;
	ID3D11ShaderResourceView** skips_view_pp;
	bool readytorender_flag = false;
	bool bufferscreated_flag = false;
	void addminmaxlevel_from_volumedata(Data_3D<float>* data, unsigned int cube_voxel_width);
	void addminmaxlevel_from_minmaxlevel();

#pragma pack 4
	struct address
	{
		unsigned int volume_minmax_start;
		unsigned int skips_start;
		unsigned int counts[3];
		unsigned int slice_pitch;
		unsigned int padding[2];
	};
	static_assert((sizeof(address) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

#pragma pack 4
	struct minmax
	{
		float min;
		float max;
		float padding[2];
	};
	static_assert((sizeof(minmax) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");	

#pragma pack 4
	struct skip
	{
		unsigned int relative;
		unsigned int absolute;
		unsigned int padding[2];
	};
	static_assert((sizeof(skip) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	std::vector<address> addresses_data;
	std::vector<minmax> minmax_data;
	std::vector<skip> skips_data;

	D3D11_SUBRESOURCE_DATA address_sr_data;
	D3D11_SUBRESOURCE_DATA minmax_sr_data;
	D3D11_SUBRESOURCE_DATA skips_sr_data;

	skip get_skip(unsigned int level, unsigned int dimension, unsigned int index);
};