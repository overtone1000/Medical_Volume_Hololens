#pragma once

#include "..\..\Common\TRM.h"
#include "d3d11_1.h"
#pragma comment(lib, "D3D11.lib")
#include "Mfidl.h"
#include "Mfapi.h"
#include "Mfplay.h"
#include "Mfreadwrite.h"
#include "Mferror.h"
#include "..\D3D\TRM_D3D.h"
//#include "ImageStream_TCPConstants2.h"
#include "Propvarutil.h"
#include "map"
#include "Mfobjects.h"
#include "thread"
#include "mutex"
#include "MF_Functions.h"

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

//libjpeg-turbo
#include <turbojpeg.h>
//#pragma comment(lib, "C:\\libjpeg-turbo64\\lib\\turbojpeg.lib") //Moved this to the project properties for linker

#include "fstream"

class MF_Grabber
{
public:
	struct Image_For_Comm
	{
		std::vector<unsigned char>* imagedata;
		unsigned int length;
	};

public:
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
		std::wstring Format() { return TRM::Strings::towstring(MF_Grabber::VideoSubtype_to_String(media_subtype)); };
		std::wstring Size() { return TRM::Strings::towstring(output_dimensions[0]) + L"x" + TRM::Strings::towstring(output_dimensions[1]); };
		std::wstring Framerate() { return TRM::Strings::towstring(output_max_framerate); };

		std::string StringRepresentation()
		{
			std::string retval = "";

			GUID mt;
			HRESULT hr;
			hr = this->mediatype->GetGUID(MF_MT_MAJOR_TYPE, &mt);
			if (mt == MFMediaType_Video)
			{
				hr = this->mediatype->GetGUID(MF_MT_SUBTYPE, &mt);

				if (hr == S_OK)
				{
					this->media_subtype = mt;

					retval += VideoSubtype_to_String(mt);
					BOOL compressed;
					this->mediatype->IsCompressedFormat(&compressed);
					if (compressed)
					{
						retval += "(comp)";
					}

					retval += ": ";


					retval += TRM::Strings::tostring(this->output_dimensions[0]) + "x" + TRM::Strings::tostring(this->output_dimensions[1]) + " ";

					retval += TRM::Strings::tostring(this->output_max_framerate) + "(fps)";

					UINT32 bitrate;
					hr = this->mediatype->GetUINT32(MF_MT_AVG_BITRATE, &bitrate);
					if (hr == S_OK)
					{
						retval += TRM::Strings::tostring(bitrate) + "(bps) ";
					}
				}
			}

			return retval;
		}
	};

	MF_Grabber();
	~MF_Grabber();

	void ReleaseResources();

private:
	std::vector<std::string> device_list;

public:
	bool FindDevices();
	std::vector<std::string>* GetDeviceList();
	std::vector<Stream>* GetStreamList();
	void EnumerateVideoDevicesToConsole();
	bool InitializeDevice(int device_index);
	void EnumerateDeviceStreamsToConsole();
	bool InitializeStream(int stream_index);
	void SetScaleRatio(int ratio);

	enum ImageStream_OutputFormat
	{
		NV12,
		H264,
		MJPG
	};
	static std::wstring CompressionFormat(ImageStream_OutputFormat format_index);

	void Start_Asynchronous_Acquisition(ImageStream_OutputFormat output_format);
	bool New_Asynchronous_Image_Available();

	std::vector<unsigned char>* GetCurrentImageUncompressedBackbufferData();
	Image_For_Comm GetCurrentImageDataAndAcquireNext();

	unsigned int GetImageWidth();
	unsigned int GetImageHeight();
	unsigned int GetImagePixelCount();
	unsigned int GetResizedImageWidth();
	unsigned int GetResizedImageHeight();
	unsigned int GetResizedImagePixelCount();
	float GetMaxFrameRate();

	int Get_Frame_Size();

	void Pause_Acquisition();
	void Resume_Acquisition();

private:
	bool paused = false;
	/*
	TRM::Time::stopwatch sw_total;
	TRM::Time::stopwatch sw_getcurrentimagedata;
	TRM::Time::stopwatch sw_pixelspaceconversion;
	TRM::Time::stopwatch sw_pixelformatconversion;
	TRM::Time::stopwatch sw_waitingforframepickup;
	TRM::Time::stopwatch sw_colorspace_conversion;
	TRM::Time::stopwatch sw_encoding;

	TRM::Time::stopwatch sw_yv12jpegsample_to_array;
	TRM::Time::stopwatch sw_yv12jpegother;

	TRM::Time::stopwatch sw_colorspace_conversion_setup;
	*/
	ImageStream_OutputFormat output_format = ImageStream_OutputFormat::NV12;
	bool discard_frames = false;

	bool ProcessSampleColorspaceConversion();
	bool ProcessSampleEncoding();

	void Asynchronous_ColorspaceConversion();
	void Asynchronous_Encoding();

	std::mutex data_mutex;
	std::vector<unsigned char> asynchronous_data_frontbuffer;
	int current_frontbuffer_size = 0;
	std::vector<unsigned char> asynchronous_data_backbuffer;
	int current_backbuffer_size = 0;
	bool asynchronous_image_available = false;

	bool continue_asynchronous_colorspaceconversion = false;
	std::thread asynchronous_colorspaceconversion_thread;

	bool continue_asynchronous_encoding = false;
	std::thread asynchronous_encoding_thread;

	ID3D11Device* dev;
	ID3D11DeviceContext* devcontext;
	//IDirectXVideoProcessorService* p_DXvp;

	bool CreateD3DDevice();
	bool CreateMediaSource(int device_index);
	bool CreateSourceReader();
	IMFSourceReader *pReader;
	IMFMediaSource *ppSource = nullptr;
	IMFActivate **ppDevices = nullptr;

	//Color space transforms
	IMFTransform* m_p_to_NV12DSP;
	IMFTransform* m_p_to_YV12DSP;
	IMFTransform* m_p_to_uncompressedDSP;
	IMFSample* Convert_SourceSample_Colorspace(IMFSample* sample, IMFTransform* p_colorspace_transform, GUID output_format);

	//Compressed General

public:
	static const DXGI_FORMAT Uncompressed_DXGI_Format;
	static const GUID Uncompressed_MF_Format;

private:
	static int Get_Max_Transform_Output_Sample_Size(IMFTransform* ptransform);
	static IMFSample* Transform_NV12Sample(IMFTransform* ptransform, IMFSample* sample, int streamsize);
	bool CompressedSample_To_Array(IMFTransform* ptransform, IMFSample* pNV12sample);
	bool CreateTransform(IMFTransform** p_transform, IMFActivate** results, UINT32 results_count);

	//H264 transform
	IMFTransform* p_H264transform;
	bool InitializeH264Encoder();
	//bool CreateH264Transform(IMFActivate** results, UINT32 results_count);

	//JPEG transform
	bool InitializeJPEGEncoder();
	bool YV12_to_JPEG(IMFSample* p_sample_YV12);
	tjhandle h_jpegCompressor;
	unsigned long jpeg_buffer_size = 0;
	std::vector<unsigned char> uncompressed_buffer;
	std::vector<unsigned char> YV12_buffer;
	unsigned char* jpeg_buffer = nullptr;
	const int JPEG_QUALITY = 75;
	//TRM::Time::stopwatch jpegcompressortestor;

	//This is for getting the uncompressed sample out as an NV12 buffer
	std::vector<unsigned char> NV12_buffer;

	//unsigned int devicecount = 0;

	//Sampling Thread
	void SampleLoop();
	bool SampleSource();
	bool continue_sampling = false;
	std::thread samplethread;
	IMFSample* p_lastsourcesample_backbuffer = nullptr;
	IMFSample* p_lastsourcesample_frontbuffer = nullptr;
	std::mutex lastsourcesamplemutex;
	IMFSample* p_colorspaceconvertedsample_frontbuffer = nullptr;
	IMFSample* p_colorspaceconvertedsample_backbuffer = nullptr;
	std::mutex colorspaceconvertedsamplemutex;

	int preserved_stream_index;
	std::vector<Stream> input_streams;

	bool FindDeviceStreams();

	LONG resize_ratio = 1;

	static std::string VideoSubtype_to_String(GUID subtype);
};