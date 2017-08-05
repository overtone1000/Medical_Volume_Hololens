#pragma once

#include "TRM_utils.h"
#include "d3d11.h"
#pragma comment(lib, "D3D11.lib")
#include "Mfidl.h"
#include "Mfapi.h"
#include "Mfplay.h"
#include "Mfreadwrite.h"
#include "Mferror.h"
#include "DXMathHelper.h"
#include "ImageStream_TCPConstants.h"
#include "Propvarutil.h"
#include "map"
#include "Mfobjects.h"
#include "thread"
#include "mutex"

//#include "dxgi.h"
//#include "Dxva2api.h"
//#pragma comment(lib, "Dxva2.lib")
#include "Codecapi.h"
#include <wmcodecdsp.h>
#pragma comment(lib, "wmcodecdspuuid.lib")

#pragma comment(lib, "Mfuuid.lib")
#pragma comment(lib, "Mfplat.lib")
#pragma comment(lib, "Mf.lib")
#pragma comment(lib, "Mfreadwrite.lib")

class MF_Grabber
{
public:
	MF_Grabber();
	~MF_Grabber();

	void ReleaseResources();

	bool FindDevices();
	void EnumerateVideoDevicesToConsole();
	bool InitializeDevice(int device_index);
	void EnumerateDeviceStreamsToConsole();
	bool InitializeStream(int stream_index);
	void SetScaleRatio(int ratio);

	enum ImageStream_OutputFormat
	{
		NV12,
		H264
	};

	void Start_Asynchronous_Acquisition(ImageStream_OutputFormat output_format);
	bool New_Asynchronous_Image_Available();
	std::vector<unsigned char>* GetCurrentImageData();

	unsigned int GetImageWidth();
	unsigned int GetImageHeight();
	unsigned int GetImagePixelCount();
	unsigned int GetResizedImageWidth();
	unsigned int GetResizedImageHeight();
	unsigned int GetResizedImagePixelCount();
	float GetMaxFrameRate();

	int Get_Frame_Size();

private:
	ImageStream_OutputFormat output_format = ImageStream_OutputFormat::NV12;
	bool SampleImage();
	void Asynchronous_Acquisition();
	std::mutex data_mutex;
	std::vector<unsigned char> asynchronous_data_frontbuffer;
	std::vector<unsigned char> asynchronous_data_backbuffer;
	bool asynchronous_image_available = false;
	bool continue_asynchronous_image_acquisition = false;
	std::thread asynchronous_image_acquisition_thread;
	int Get_H264_Stream_Size();

	IMFSample* Convert_SourceSample_To_NV12(IMFSample* sample);
	
	IMFSample* Convert_NV12Sample_To_H264(IMFSample* sample, int streamsize);

	ID3D11Device* dev;
	ID3D11DeviceContext* devcontext;
	//IDirectXVideoProcessorService* p_DXvp;

	bool CreateD3DDevice();
	bool CreateMediaSource(int device_index);
	bool CreateSourceReader();
	IMFSourceReader *pReader;
	IMFMediaSource *ppSource = nullptr;
	IMFActivate **ppDevices = nullptr;

	//NV12 transform
	IMFTransform* m_p_to_NV12DSP;

	//H264 transform
	IMFTransform* p_H264transform;
	bool InitializeH264Encoder();
	bool CreateH264Transform(IMFActivate** results, UINT32 results_count);

	unsigned int devicecount=0;

	struct Stream
	{
		int index;
		float output_max_framerate;
		unsigned int output_dimensions[2];
		IMFMediaType* mediatype;
		GUID media_subtype;
		void Release()
		{
			if (mediatype)
			{
				mediatype->Release();
				mediatype = nullptr;
			}
		}
	};

	//static bool convert_sample_format(IMFSample* p_input, GUID input_format, IMFSample* p_output, GUID output_format);
	static bool sample_to_array_H264(std::vector<unsigned char>* databuffer, IMFSample* pSample, int size);
	static bool decode(std::vector<unsigned char>* databuffer, IMFSample* pSample, GUID sample_format, int width, int height);

	int stream_index;
	std::vector<Stream> streams;

	bool FindDeviceStreams();

	TRM_utils::stopwatch sw_grab;
	TRM_utils::stopwatch sw_read;
	TRM_utils::stopwatch sw_decode;
	LONG resize_ratio = 1;

	std::string VideoSubtype_to_String(GUID subtype);
};