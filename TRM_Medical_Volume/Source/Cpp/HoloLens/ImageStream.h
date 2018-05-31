#pragma once

#include "d3d11_1.h"
#include "..\Common\TRM_utils.h"
#include "..\Medical_Volume\Medical_Texture2D.h"
#include "..\Graphics\Spatial\transform_transition.h" //Transform_Transition.h"
#include "ShaderSet_Hololens.h"
#include "ViewProjection.h"
#include <thread>
#include "..\Network\TCP.h"
#include "..\Network\UDP.h"
#include "..\Medical_Volume\ImageStream_TCPConstants2.h"
#include "..\Graphics\MediaFoundation\MF_Functions.h"
#include "..\Graphics\Common\DebugRenderer.h"
#include "..\Graphics\Common\Renderable.h"
#include "ButtonTypes.h"
#include "UserInputInterface.h"
#include "TreeMenu.h"

//For video decoder
#include "Mfapi.h"
#include "Mftransform.h"
#pragma comment(lib, "Mfuuid.lib") //resolves several external declarations (GUIDs mostly...)
#include "Mferror.h"

//Trying MF...not all of these are totally necessary...

//#include "Mfidl.h"
//#include "Mfapi.h"
//#include "Mfplay.h"
//#include "Mfreadwrite.h"
//#include "Mferror.h"
//#include "Propvarutil.h""

//#include <wmcodecdsp.h>
//#pragma comment(lib, "wmcodecdspuuid.lib")
//#pragma comment(lib, "Mfplat.lib")

//#pragma comment(lib, "Mf.lib")
//#pragma comment(lib, "Mfreadwrite.lib")

using namespace Windows::Graphics::Holographic;
using namespace Windows::UI::Input::Spatial;
using namespace WindowsHolographicCodeSamples;


DEFINE_GUID(D3D11_DECODER_PROFILE_H264_IDCT_tesNOFGT, 0x1b81be66, 0xa0c7, 0x11d3, 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5);


class ImageStream:
	protected TCP,
	protected UDP,
	public Renderable,
	public UserInputInterface,
	public ButtonHandler
{
public:
	ImageStream();
	~ImageStream();
	//Primary Functions
	void InitializeAsynchronously(ID3D11Device* device, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection);
	void Initialize(ID3D11Device* device, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection);
	void Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	void Update(ID3D11Device* device, PerspectiveTransform* head_perspective, long long currenttime);
	//Gets rid of all created resources
	void ReleaseResources();

	void SetOrientation(DirectX::XMFLOAT3 new_position, Windows::Perception::People::HeadPose^ head, long long currenttime);
	void SetOrientation(PerspectiveTransform* head_perspective, long long currenttime);

	void EnableRendering();
	void DisableRendering();
	bool RenderingEnabled();

public:
	ImageStreamMenu menu;

	//UserInputInterface implementations
	void Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args);

	void SourceDetected(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourcePressed(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceReleased(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceLost(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);

	void NavigationStarted(SpatialGestureRecognizer^ sender, SpatialNavigationStartedEventArgs^ args);
	void NavigationUpdated(SpatialGestureRecognizer^ sender, SpatialNavigationUpdatedEventArgs^ args);
	void NavigationCompleted(SpatialGestureRecognizer^ sender, SpatialNavigationCompletedEventArgs^ args);
	void NavigationCanceled(SpatialGestureRecognizer^ sender, SpatialNavigationCanceledEventArgs^ args);

	//ImageStreamButtonHanlder implementations
	void ButtonAction(long long currenttime, Button* button);

private:
	enum InteractionMode
	{
		None,
		Moving,
		Scaling,
		Rotation
	};
	InteractionMode imode = InteractionMode::Moving;

	static PerspectiveTransform default_orientation_view;
	bool face_me_flag = false;
protected:
	RegularGrid model;

private:
	bool rendering_enabled = true;

private:

	void HandleTCPCommand(SOCKET command_received_socket, int command, std::vector<char> data);
	void HandleUDPCommand(int command, const char* data, int data_length);

	//Video stuff
	ID3D11VideoDevice* p_videodevice;
	ID3D11VideoContext* p_videocontext; //To avoid thread safety, don't keep a reference to this.

	//Generic video decompression
	static bool CreateSoftweVideoDecoderFromActivate(IMFActivate** decoders, UINT32 decoder_count, IMFTransform** p_videodecoder);
	

	//Video decoding stuff
	//For converting H264 to NV12
	IMFTransform* p_MFh264decoder;
	ID3D11VideoDecoder* p_videodecoder;
	void Create_h264toNV12_SoftwareVideoDecoder();
	bool Create_h264toNV12_HardwareVideoDecoder(ID3D11Device* device);
	bool CreateHardwareDecoderFromDescription(ID3D11VideoDevice* vd, D3D11_VIDEO_DECODER_DESC decoderdescription);
	bool DecodeH264(unsigned char* data, int data_length);
	bool ProcessH264Output();
	bool HandleH264StreamChange();
	long lastsampletime=0;

	//For converting MJPEG to NV12
	IMFTransform* p_MF_MJPEGdecoder;
	void Create_MJPEGtoNV12_SoftwareVideoDecoder();
	void Update_MJPEGtoNV12_SoftwareVideoDecoder();
	bool DecodeMJPEG(unsigned char* data, int data_length);
	bool ProcessMJPGOutput();

	//Video processor stuff. This was a previous attempt to convert NV12 to RGB.
	//The object creation succeeded on the HoloLens but failed on the emulator.
	//This was abandoned in favor of simply loading NV12 directly into textures.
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
	void ConfigureVideoProcessorTextures(ID3D11Device* device);
	bool video_processor_context_initialized = false;
	void ConfigureVideoProcessorContext(ID3D11DeviceContext* devcon);
	void ConfigureVideoProcessorSRVs(ID3D11DeviceContext* devcon);	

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
	bool accepting_image_updates = false;
	bool set_texture_parameters_flag = false;
	void SetTextureParameters(ID3D11Device* device, float width);
	void UpdateTexture(ID3D11DeviceContext* deviceContext);
	unsigned int image_height;
	unsigned int image_width;

	ViewProjection* view_projection;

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
	//Mesh<VertexType_col> mesh_frame_selected;

	//Default and dynamic buffers
	bool UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);

	//Shaders
	ShaderSet_Hololens t_shader_hl;
	ShaderSet_Hololens tNV12_shader_hl;
	ShaderSet_Hololens cline_shader_hl;
	ShaderSet_Hololens cline_shader_hl_notransform;
	
	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);

	//Texture and sampler
	

	ID3D11BlendState* g_pBlendState;
	ID3D11SamplerState* GetSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* CreateSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* sampler = nullptr;

	HRESULT FindBOBProcessorIndex(DWORD* pIndex);
};