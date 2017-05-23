#pragma once

#include "Medical_Texture_Base.h"
#include "Data_3D.h"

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
	bool CreateTexture(bool raycasting_enabled);
	Data_3D<float> volumedata;
	void initialize_to_placeholder();
	void ReleaseData();
	void ReleaseResources();
	static const D3D11_INPUT_ELEMENT_DESC vertex_input_description();
	static const D3D11_INPUT_ELEMENT_DESC texture_input_description();
	static const D3D11_INPUT_ELEMENT_DESC color_input_description();
	static const D3D11_INPUT_ELEMENT_DESC normal_input_description();
	static const D3D11_INPUT_ELEMENT_DESC uinteger_input_description();

	struct RayCastingOptimizationBuffers
	{
		unsigned int maxmin_level_count;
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
		void Release();
	};
	RayCastingOptimizationBuffers* get_raycasting_buffers();
	void UpdateRaycastingBuffers();
protected:
	void addminmaxlevel_from_volumedata();
	void addminmaxlevel_from_minmaxlevel();
	bool CreateTexture();
	bool CreateRaycastingBuffers();
	ID3D11Texture3D * tex_3D;
	RayCastingOptimizationBuffers raycasting_buffers;

#pragma pack 4
	struct address
	{
		unsigned int volume_minmax_start;
		unsigned int skips_start;
		unsigned int x_count;
		unsigned int y_count;
		unsigned int z_count;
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

	std::vector<address> addresses_data;
	std::vector<minmax> minmax_data;
	std::vector<unsigned int> skips_data;

	D3D11_SUBRESOURCE_DATA address_sr_data;
	D3D11_SUBRESOURCE_DATA minmax_sr_data;
	D3D11_SUBRESOURCE_DATA skips_sr_data;
};

