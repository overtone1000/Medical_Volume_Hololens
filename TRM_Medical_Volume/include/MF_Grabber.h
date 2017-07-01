#pragma once

#include "TRM_utils.h"
#include "d3d11.h"
#include "Mfidl.h"
#include "Mfapi.h"
#include "Mfplay.h"
#include "Mfreadwrite.h"
#include "Mferror.h"
#include "DXMathHelper.h"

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

	bool GetImage(std::vector<XMFLOAT3>* databuffer);
	unsigned int GetImageWidth();
	unsigned int GetImageHeight();
	unsigned int GetImagePixelCount();
	float GetMaxFrameRate();
private:
	bool CreateMediaSource(int device_index);
	bool CreateSourceReader();
	IMFSourceReader *pReader;
	IMFMediaSource *ppSource = nullptr;
	IMFActivate **ppDevices = nullptr;
	IMFSample* pSample;
	
	unsigned int devicecount=0;

	struct Stream
	{
		int index;
		float output_max_framerate;
		unsigned int output_dimensions[2];
		IMFMediaType* mediatype;
		void Release()
		{
			if (mediatype)
			{
				mediatype->Release();
				mediatype = nullptr;
			}
		}
	};

	
	bool decode(std::vector<XMFLOAT3>* databuffer, IMF2DBuffer2* p2DBuffer);

	int stream_index;
	std::vector<Stream> streams;

	bool FindDeviceStreams();
};