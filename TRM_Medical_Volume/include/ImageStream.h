#pragma once

#include "d3d11_1.h"
#include "TRM_utils.h"
#include "Medical_Texture2D.h"
#include "Transform_Transition.h"
#include "ShaderSet_Hololens.h"
#include "ViewProjection.h"
#include <thread>
#include "TCP.h"
#include "ImageStream_TCPConstants.h"

//Trying MF...not all of these are totally necessary...
/*
#include "Mfidl.h"
#include "Mfapi.h"
#include "Mfplay.h"
#include "Mfreadwrite.h"
#include "Mferror.h"
#include "Propvarutil.h""

#include <wmcodecdsp.h>
#pragma comment(lib, "wmcodecdspuuid.lib")

#pragma comment(lib, "Mfuuid.lib")
#pragma comment(lib, "Mfplat.lib")
#pragma comment(lib, "Mf.lib")
#pragma comment(lib, "Mfreadwrite.lib")
*/
//Trying MF....

using namespace Windows::Graphics::Holographic;
using namespace Windows::UI::Input::Spatial;
using namespace WindowsHolographicCodeSamples;

class ImageStream:public RegularGrid_SpatialModel, protected TCP
{
public:
	ImageStream();
	~ImageStream();
	//Primary Functions
	void InitializeAsynchronously(ID3D11Device* device, ID3D11DeviceContext* deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection);
	void Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection);
	bool Initialized();
	void Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	void Update(ID3D11Device* device, HolographicFrame^ holographicFrame, SpatialInteractionSourceState^ pointerState);
	//Gets rid of all created resources
	void ReleaseResources();

	void SetOrientation(DirectX::XMFLOAT3 new_position, Windows::Perception::People::HeadPose^ head, long long currenttime);

private:

	void HandleTCPCommand(SOCKET command_received_socket, int command, std::vector<char> data);

	//Vide processor stuff
	ID3D11VideoDevice* p_videodevice;
	ID3D11VideoContext* p_videocontext; //To avoid thread safety, don't keep a reference to this.
	ID3D11VideoDecoder* p_videodecoder;
	ID3D11VideoProcessorEnumerator1* p_vpe;
	ID3D11VideoProcessor* p_NV12toRGB32processor;
	ID3D11VideoProcessorOutputView* p_vpov;
	ID3D11VideoProcessorInputView* p_vpiv;
	ID3D11Texture2D* p_inputtex;
	ID3D11Texture2D* p_outputtex;
	D3D11_VIDEO_PROCESSOR_STREAM vpstream;
	int video_stream_index = 0;
	unsigned long video_processor_index = 0;
	unsigned int video_stream_count = 0;
	unsigned int rate_conversion_index = 0;
	unsigned int output_frame = 0;
	bool perform_blit = false;
	void CreateVideoProcessor(ID3D11Device* device);
	void ConfigureVideoProcessor(ID3D11DeviceContext* devcon);
	void ConfigureVideoProcessorTextures(ID3D11Device* device);
	void ConfigureVideoProcessorSRVs(ID3D11DeviceContext* devcon);
	

	//Raw B8G8R8X8 texture stuff
	bool update_texture_B8G8R8X8 = true;
	ID3D11Texture2D* tex_B8G8R8X8 = nullptr;
	ID3D11ShaderResourceView* srv_B8G8R8X8 = nullptr;
	D3D11_TEXTURE2D_DESC pDesc_B8G8R8X8;
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc_B8G8R8X8;
	ImageStream_TCPConstants::pixel_b8g8r8a8* imagedata_B8G8R8X8 = nullptr;
	std::mutex image_data_buffer_mutex_B8G8R8X8;
	void CreateB8G8R8X8ImageDataBuffers();

	//Raw NV12 texture stuff
	bool update_texture_NV12 = true;
	ID3D11Texture2D* tex_NV12 = nullptr;
	ID3D11ShaderResourceView* srv_NV12_luma = nullptr;
	ID3D11ShaderResourceView* srv_NV12_chroma = nullptr;
	D3D11_TEXTURE2D_DESC pDesc_NV12;
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc_NV12_luma;
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc_NV12_chroma;
	std::vector<unsigned char> imagedata_NV12;
	std::mutex image_data_buffer_mutex_NV12;
	void CreateNV12ImageDataBuffer();

	//Generic objects and functions used by any given method
	
	bool set_texture_parameters_flag = false;
	void SetTextureParameters(ID3D11Device* device, float width);
	void UpdateTexture(ID3D11DeviceContext* deviceContext);
	unsigned int image_height;
	unsigned int image_width;

	ViewProjection* view_projection;

	//Initialization flag. Render and update should return without action if false.
	bool initialized = false;
	std::thread initialization_thread;
	bool context_initialized = false;
	bool image_params_initialized = false;

	//Create any static resources that are infrequently updated, including the vertex and index buffers
	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT2 texture;
	};

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};
	
	Mesh<VertexType_tex> mesh_image; //= Mesh<VertexType_tex>(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	Mesh<VertexType_col> mesh_frame;

	//Default and dynamic buffers
	bool UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);

	//Shaders
	ShaderSet_Hololens t_shader_hl;
	ShaderSet_Hololens tNV12_shader_hl;
	ShaderSet_Hololens cline_shader_hl;
	
	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);

	//Texture and sampler
	

	ID3D11BlendState* g_pBlendState;
	ID3D11SamplerState* GetSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* CreateSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* sampler = nullptr;

	HRESULT FindBOBProcessorIndex(DWORD* pIndex);
};