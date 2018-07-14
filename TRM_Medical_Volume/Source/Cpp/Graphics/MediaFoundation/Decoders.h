#pragma once

#include "MF_Functions.h"

#include <vector>
#include <mutex>

//For video decoder
#include "Mfapi.h"
#include "Mftransform.h"
#pragma comment(lib, "Mfuuid.lib") //resolves several external declarations (GUIDs mostly...)
#include "Mferror.h"

#include <d3d11_1.h>

DEFINE_GUID(D3D11_DECODER_PROFILE_H264_IDCT_tesNOFGT, 0x1b81be66, 0xa0c7, 0x11d3, 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5);

namespace Decoders
{
	bool CreateSoftwareVideoDecoderFromActivate(IMFActivate** decoders, UINT32 decoder_count, IMFTransform** p_videodecoder);

	class NV12_Resources
	{
	public:
		NV12_Resources();
		~NV12_Resources();

		void UpdateSize(unsigned int image_width, unsigned int image_height);
		void CreateTextures(ID3D11Device* device);
		void UpdateTextures(ID3D11DeviceContext* context);
		void UpdateData(const char* data, int data_length);
		//Raw NV12 texture stuff
		
		ID3D11Texture2D* texture = nullptr;
		ID3D11ShaderResourceView* srv_luma = nullptr;
		ID3D11ShaderResourceView* srv_chroma = nullptr;
		//
		//
		std::vector<unsigned char> image_data;
		std::mutex image_data_mutex;

		unsigned int image_width=50;
		unsigned int image_height=50;
	};

	class Decoder_MJPEG_to_NV12
	{
	public:
		Decoder_MJPEG_to_NV12();
		~Decoder_MJPEG_to_NV12();
		IMFTransform* p_MF_MJPEGdecoder;
		bool Initialize();
		bool Update(unsigned int image_width, unsigned int image_height);
		bool Tranform(NV12_Resources* nv12, unsigned char* mjpeg_data, int data_length);
		bool Process(NV12_Resources* nv12);
	};

};