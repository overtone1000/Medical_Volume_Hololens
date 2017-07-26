#include "pch.h"
#include "MF_Grabber.h"

MF_Grabber::MF_Grabber()
{
	CoInitialize(NULL);
}

MF_Grabber::~MF_Grabber()
{
	CoUninitialize();
}

void MF_Grabber::ReleaseResources()
{
	if (p_activate_H264transform)
	{
		p_activate_H264transform->ShutdownObject();
		p_activate_H264transform->Release();
		p_activate_H264transform = nullptr;
	}
	if (p_H264transform)
	{
		p_H264transform->Release();
		p_H264transform = nullptr;
	}
	if (dev)
	{
		dev->Release();
		dev = nullptr;
	}
	if (devcontext)
	{
		devcontext->Release();
		devcontext = nullptr;
	}
	if (pReader)
	{
		pReader->Release();
		pReader = nullptr;
	}
	if (ppDevices)
	{
		for (int n = 0; n < devicecount; n++)
		{
			if (ppDevices[n])
			{
				ppDevices[n]->Release();
				ppDevices[n] = nullptr;
			}
		}
		ppDevices = nullptr;
	}
	devicecount = 0;

	if (ppSource)
	{
		(ppSource)->Shutdown();
		(ppSource)->Release();
		(ppSource) = nullptr;
	}

	for (auto it = streams.begin(); it != streams.end(); it++)
	{
		it->Release();
	}
	streams.clear();

	MFShutdown();
}

bool MF_Grabber::FindDevices()
{
	devicecount = 0;

	bool retval = true;

	IMFAttributes *pConfig = NULL;

	// Create an attribute store to hold the search criteria.
	HRESULT hr = MFCreateAttributes(&pConfig, 1);

	// Request video capture devices.
	if (SUCCEEDED(hr))
	{
		hr = pConfig->SetGUID(
			MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
			MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID
		);
	}
	else
	{
		TRM_utils::console("Device request failed.");
		retval = false;
	}

	// Enumerate the devices,
	if (SUCCEEDED(hr))
	{
		hr = MFEnumDeviceSources(pConfig, &ppDevices, &devicecount);
	}
	else
	{
		TRM_utils::console("Device enumeration failed.");
		retval = false;
	}

	if (devicecount <= 0 )
	{
		TRM_utils::console("No devices found.");
		retval = false;
	}

	pConfig->Release();
	return retval;
}

void MF_Grabber::EnumerateVideoDevicesToConsole()
{	
	//Write to console
	for (DWORD i = 0; i < devicecount; i++)
	{
		HRESULT hr = S_OK;
		WCHAR *szFriendlyName = NULL;

		// Try to get the display name.
		UINT32 cchName;
		hr = ppDevices[i]->GetAllocatedString(
			MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME,
			&szFriendlyName, &cchName);

		if (SUCCEEDED(hr))
		{
			TRM_utils::console(TRM_utils::tostring(i) + ". " + TRM_utils::utf8_encode(szFriendlyName));
		}
		CoTaskMemFree(szFriendlyName);
	}
}

bool MF_Grabber::InitializeDevice(int device_index)
{	
	if (device_index<0 || device_index>devicecount-1)
	{
		TRM_utils::console("Device index provided is invalid. An integer from 0 to " + TRM_utils::tostring(devicecount-1) + " was expected.");
		return false;
	}

	if (!CreateD3DDevice())
	{
		TRM_utils::console("D3D Device creation failed.");
		return false;
	}

	if (!CreateMediaSource(device_index))
	{
		TRM_utils::console("Media source creation failed.");
		return false;
	}

	if (!CreateSourceReader())
	{
		TRM_utils::console("Source reader creation failed.");
		return false;
	}

	if (!FindDeviceStreams())
	{
		TRM_utils::console("No device streams found.");
		return false;
	}

	return true;
}

bool MF_Grabber::CreateMediaSource(int device_index)
{
	bool retval = true;

	if (ppSource)
	{
		ppSource->Release();
		ppSource = nullptr;
	}

	// Create a media source for the selected device
	HRESULT hr = ppDevices[device_index]->ActivateObject(IID_PPV_ARGS(&ppSource));
	if (hr != S_OK)
	{
		TRM_utils::console("Could not activate source object.");
		retval = false;
	}
	
	if (retval)
	{
		TRM_utils::console("Media source initialized created.");
	}

	return retval;
}

bool MF_Grabber::CreateSourceReader()
{

	// Initialize the COM runtime.
	HRESULT hr;
	
	//hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	//if (SUCCEEDED(hr))
	//{
		// Initialize the Media Foundation platform.
		hr = MFStartup(MF_VERSION);
		if (SUCCEEDED(hr))
		{
			// Create the source reader.
			
			hr = MFCreateSourceReaderFromMediaSource(ppSource, NULL, &pReader);
			
			// Shut down Media Foundation.
		}
	//}

	if (hr != S_OK)
	{
		return false;
	}
	else
	{
		TRM_utils::console("Source reader created.");
		return true;
	}

}

bool MF_Grabber::decode(std::vector<ImageStream_TCPConstants::pixel_b8g8r8a8>* databuffer, IMFSample* pSample, GUID sample_format, int width, int height)
{	
	HRESULT hr;
	bool retval=true;

	IMFMediaBuffer* pBuffer = nullptr;

	hr = pSample->ConvertToContiguousBuffer(&pBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Contiguous buffer conversion failed.");
		retval = false;
	}
	
	IMF2DBuffer2 * p2DBuffer;
	hr = pBuffer->QueryInterface<IMF2DBuffer2>(&p2DBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Interface query failed.");
		retval = false;
	}

	if (databuffer->size() != width*height)
	{
		databuffer->resize(width*height);
	}

	BYTE* rawbuffer;
	BYTE* rawbufferdummy;
	LONG rbpitch;
	DWORD length;
	//hr = p2DBuffer->Lock2D(&rawbuffer, &rbpitch);
	hr = p2DBuffer->Lock2DSize(MF2DBuffer_LockFlags::MF2DBuffer_LockFlags_Read, &rawbuffer, &rbpitch, &rawbufferdummy, &length);

	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't lock p2DBuffer");
		retval=false;
	}

	if (sample_format == MFVideoFormat_RGB24)
	{
		uint32_t* pDest = (uint32_t*)(*databuffer).data();
		BYTE* pSrcArr = new BYTE[width*height*3];
		uint32_t* pSrc = (uint32_t*)pSrcArr;

		for (int y = 0; y < height; y++)
		{
			memcpy(pSrcArr + y*width*3, rawbuffer + y*rbpitch, width * 3);
		}

		int dbi;
		int rbi_y;

		for (int n = 0; n < width*height; n+=4)
		{
			uint32_t sa = pSrc[0];
			uint32_t sb = pSrc[1];
			uint32_t sc = pSrc[2];

			pDest[n + 0] = sa;
			pDest[n + 1] = (sa >> 24) | (sb << 8);
			pDest[n + 2] = (sb >> 16) | (sc << 16);
			pDest[n + 3] = sc >> 8;

			pSrc += 3;
		}

		delete[] pSrcArr;
		
		/*
		for (int y = 0; y < height; y++)
		{
			rbi_y = y*rbpitch;
			dbi = y*width;
			for (int x = 0; x < width; x++)
			{
				*(pDest + (dbi + x) * 4) = *(rawbuffer + rbi_y + x * 3);
				*(pDest + (dbi + x) * 4 + 1) = *(rawbuffer + rbi_y + x * 3 + 1);
				*(pDest + (dbi + x) * 4 + 2) = *(rawbuffer + rbi_y + x * 3 + 2);
				*(pDest + (dbi + x) * 4 + 3) = 1.0f;
				//memcpy(&color, raw, 3);
				//(*databuffer)[dbi+x] = color;
			}
		}
		*/
	}
	else if (sample_format == MFVideoFormat_RGB32)
	{
	void* pDest;
	void* pSource;

	for (int y = 0; y < height; y++)
	{
		pDest = &((*databuffer)[y*width]);
		pSource = rawbuffer + y*rbpitch;
		memcpy(pDest, pSource, width * 4);
	}

	//Works but very slow!
	/*
	float maxbyte = (float)UINT8_MAX;
	BYTE* raw;
	int dbi;
	int rbi_y;
	ImageStream_TCPConstants::pixel_b8g8r8a8 color;
	color.a = 1.0;

	sw_iteration.start();
	for (int y = 0; y < height; y++)
	{
		rbi_y = y*rbpitch;
		for (int x = 0; x < width; x++)
		{
			dbi = x + y*width;
			raw = rawbuffer + rbi_y + x * 4;

			memcpy(&color, raw, 3);
			(*databuffer)[dbi] = color;
		}
	}
	sw_iteration.stop();
	*/
	}
	else
	{
		TRM_utils::console("No decoding function defined for this data subtype.");
		retval = false;
	}

	if (pBuffer)
	{
		pBuffer->Release();
	}
	if (p2DBuffer)
	{
		p2DBuffer->Release();
	}

	return retval;
}

bool MF_Grabber::decode(std::vector<unsigned char>* databuffer, IMFSample* pSample, GUID sample_format, int width, int height)
{
	HRESULT hr;
	bool retval = true;

	IMFMediaBuffer* pBuffer = nullptr;

	hr = pSample->ConvertToContiguousBuffer(&pBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Contiguous buffer conversion failed.");
		retval = false;
	}

	IMF2DBuffer2 * p2DBuffer;
	hr = pBuffer->QueryInterface<IMF2DBuffer2>(&p2DBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Interface query failed.");
		retval = false;
	}
	
	BYTE* rawbuffer;
	BYTE* rawbufferdummy;
	LONG rbpitch;
	DWORD length;
	//hr = p2DBuffer->Lock2D(&rawbuffer, &rbpitch);
	hr = p2DBuffer->Lock2DSize(MF2DBuffer_LockFlags::MF2DBuffer_LockFlags_Read, &rawbuffer, &rbpitch, &rawbufferdummy, &length);

	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't lock p2DBuffer");
		retval = false;
	}

	if (sample_format == MFVideoFormat_NV12)
	{
		void* pDest;
		void* pSource;

		int buffersize = width*height*1.5;
		int bufferrows = height*1.5;
		
		if (databuffer->size() != buffersize)
		{
			databuffer->resize(buffersize);
		}

		for (int y = 0; y < bufferrows; y++)//number of rows is 50% greater than the image height in pixels
		{
			pDest = &((*databuffer)[y*width]);
			pSource = rawbuffer + y*rbpitch;
			memcpy(pDest, pSource, width); //for rows, bytes to copy is equal to image width
		}
	}
	else
	{
		TRM_utils::console("No decoding function defined for this data subtype.");
		retval = false;
	}

	if (pBuffer)
	{
		pBuffer->Release();
	}
	if (p2DBuffer)
	{
		p2DBuffer->Release();
	}

	return retval;
}

bool MF_Grabber::FindDeviceStreams()
{
	for (auto it = streams.begin(); it != streams.end(); it++)
	{
		it->Release();
	}
	streams.clear();

	HRESULT hr = S_OK;
	DWORD dwMediaTypeIndex = 0;
	DWORD dwStreamIndex = 0;

	bool keepchecking = true;

	unsigned int number = 0;
	while (keepchecking)
	{
		IMFMediaType *pType = NULL;
		hr = pReader->GetNativeMediaType(dwStreamIndex, dwMediaTypeIndex, &pType);
		if (hr == MF_E_INVALIDSTREAMNUMBER)
		{
			keepchecking = false;
			break;
		}
		if (hr == MF_E_NO_MORE_TYPES)
		{
			dwMediaTypeIndex = 0;
			dwStreamIndex++;
		}
		else if (hr == S_OK)//(SUCCEEDED(hr))
		{
			Stream s;
			s.index = dwStreamIndex;
			s.mediatype = pType;

			UINT64 framesize;
			hr = pType->GetUINT64(MF_MT_FRAME_SIZE, &framesize);
			if (hr == S_OK)
			{
				UINT32* framesizes = (UINT32*)&framesize;
				s.output_dimensions[0] = framesizes[1];
				s.output_dimensions[1] = framesizes[0];
			}

			UINT64 framerate;
			hr = pType->GetUINT64(MF_MT_FRAME_RATE, &framerate);
			if (hr == S_OK)
			{
				UINT32* framerates = (UINT32*)&framerate;
				s.output_max_framerate = (float)framerates[1] / (float)framerates[0];
			}

			streams.push_back(s);
			++dwMediaTypeIndex;
			//pType->Release();
		}
		else
		{
			keepchecking = false;
			TRM_utils::console("Loop exited prematurely.");
			return false;
		}
	}

	return true;
}

std::string MF_Grabber::VideoSubtype_to_String(GUID subtype)
{
	if (subtype == MFVideoFormat_RGB8)
	{
		return "RGB8";
	}
	else if (subtype == MFVideoFormat_RGB24)
	{
		return "RGB24";
	}
	else if (subtype == MFVideoFormat_RGB32)
	{
		return "RGB32";
	}
	else if (subtype == MFVideoFormat_RGB555)
	{
		return "RGB5";
	}
	else if (subtype == MFVideoFormat_RGB565)
	{
		return "RGB565";
	}
	else if (subtype == MFVideoFormat_RGB555)
	{
		return "RGB555";
	}
	else if (subtype == MFVideoFormat_AYUV)
	{
		return "AYUV";
	}
	else if (subtype == MFVideoFormat_I420)
	{
		return "I420";
	}
	else if (subtype == MFVideoFormat_IYUV)
	{
		return "IYUV";
	}
	else if (subtype == MFVideoFormat_NV11)
	{
		return "NV11";
	}
	else if (subtype == MFVideoFormat_NV12)
	{
		return "NV12";
	}
	else if (subtype == MFVideoFormat_UYVY)
	{
		return "UYVY";
	}
	else if (subtype == MFVideoFormat_Y41P)
	{
		return "Y41P";
	}
	else if (subtype == MFVideoFormat_Y41T)
	{
		return "Y41T";
	}
	else if (subtype == MFVideoFormat_Y42T)
	{
		return "Y42T";
	}
	else if (subtype == MFVideoFormat_YUY2)
	{
		return "YUY2";
	}
	else if (subtype == MFVideoFormat_YVU9)
	{
		return "YVU9";
	}
	else if (subtype == MFVideoFormat_YV12)
	{
		return "YV12";
	}
	else if (subtype == MFVideoFormat_YVYU)
	{
		return "YVYU";
	}
	else
	{
		return "Other unrecognized subtype";
	}
}

void MF_Grabber::EnumerateDeviceStreamsToConsole()
{
	HRESULT hr;
	unsigned int number = 0;
	for (auto it = streams.begin(); it != streams.end(); it++)
	{
		GUID mt;
		hr = it->mediatype->GetGUID(MF_MT_MAJOR_TYPE, &mt);
		if (mt == MFMediaType_Video)
		{
			hr = it->mediatype->GetGUID(MF_MT_SUBTYPE, &mt);

			if (hr == S_OK)
			{
				it->media_subtype = mt;

				std::string consolestr;
				consolestr += TRM_utils::tostring(number) + ". " + "Stream=" + TRM_utils::tostring(it->index) + " ";
				number++;

				consolestr += VideoSubtype_to_String(mt);
				BOOL compressed;
				it->mediatype->IsCompressedFormat(&compressed);
				if (compressed)
				{
					consolestr += "(compressed type)";
				}

				consolestr += ": ";

				
				consolestr += TRM_utils::tostring(it->output_dimensions[0]) + "x" + TRM_utils::tostring(it->output_dimensions[1]) + " ";
				
				consolestr += TRM_utils::tostring(it->output_max_framerate) + "(fps)";

				UINT32 bitrate;
				hr = it->mediatype->GetUINT32(MF_MT_AVG_BITRATE, &bitrate);
				if (hr == S_OK)
				{
					consolestr += TRM_utils::tostring(bitrate) + "(bps) ";
				}				

				TRM_utils::console(consolestr);
			}
		}
	}	
}

bool MF_Grabber::InitializeStream(int stream_index)
{
	HRESULT hr;

	this->stream_index = -1;

	bool retval = true;

	if (stream_index<0 || stream_index>streams.size() - 1)
	{
		TRM_utils::console("Stream index provided in invalid. An integer from 0 to " + TRM_utils::tostring(stream_index > streams.size() - 1) + " was expected.");
		retval = false;
	}

	this->stream_index = stream_index;

	hr = pReader->SetCurrentMediaType(streams[stream_index].index, NULL, streams[stream_index].mediatype);

	IMFMediaType* pColorDSPRGB32OutputType;
	IMFMediaType* pColorDSPNV12OutputType;
	IMFMediaType* pResizeDSPOutputType;

	//DSP output MediaType
	hr = MFCreateMediaType(&pColorDSPRGB32OutputType);
	streams[stream_index].mediatype->CopyAllItems(pColorDSPRGB32OutputType);
	hr = pColorDSPRGB32OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPRGB32OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
	
	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_RGB32DSP));
	hr = m_p_to_RGB32DSP->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = m_p_to_RGB32DSP->SetOutputType(0, pColorDSPRGB32OutputType, 0);

	hr = MFCreateMediaType(&pColorDSPNV12OutputType);
	streams[stream_index].mediatype->CopyAllItems(pColorDSPNV12OutputType);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);

	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_NV12DSP));
	hr = m_p_to_NV12DSP->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = m_p_to_NV12DSP->SetOutputType(0, pColorDSPNV12OutputType, 0);

	hr = CoCreateInstance(CLSID_CResizerDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_pSizeDSP));
	if (hr != S_OK)
	{
		TRM_utils::console("Failed to create resizer.");
	}
	//Configure the resizer
	IPropertyStore* pResizePS;
	hr = m_pSizeDSP->QueryInterface<IPropertyStore>(&pResizePS);
	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't get property store interface.");
	}
	
	//Resizer output MediaType
	hr = MFCreateMediaType(&pResizeDSPOutputType);
	pColorDSPRGB32OutputType->CopyAllItems(pResizeDSPOutputType);
	hr = MFSetAttributeSize(pResizeDSPOutputType, MF_MT_FRAME_SIZE, GetResizedImageWidth(), GetResizedImageHeight());

	PROPVARIANT prop;

	InitPropVariantFromInt32(0, &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_SRC_LEFT, prop);
	pResizePS->SetValue(MFPKEY_RESIZE_SRC_TOP, prop);
	InitPropVariantFromInt32(GetImageWidth(), &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_SRC_WIDTH, prop);
	InitPropVariantFromInt32(GetImageHeight(), &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_SRC_HEIGHT, prop);

	InitPropVariantFromInt32(0, &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_DST_LEFT, prop);
	pResizePS->SetValue(MFPKEY_RESIZE_DST_TOP, prop);
	InitPropVariantFromInt32(GetResizedImageWidth(), &prop);
	//InitPropVariantFromInt32(GetImageWidth(), &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_DST_WIDTH, prop);
	InitPropVariantFromInt32(GetResizedImageHeight(), &prop);
	//InitPropVariantFromInt32(GetImageHeight(), &prop);
	pResizePS->SetValue(MFPKEY_RESIZE_DST_HEIGHT, prop);

	//TODO
	hr = m_pSizeDSP->SetInputType(0, pColorDSPRGB32OutputType, 0); //Will need to modify this to adapt to the input type later...
	hr = m_pSizeDSP->SetOutputType(0, pResizeDSPOutputType, 0);

	if (pColorDSPRGB32OutputType)
	{
		pColorDSPRGB32OutputType->Release();
		pColorDSPRGB32OutputType = nullptr;
	}
	
	if (pColorDSPNV12OutputType)
	{
		pColorDSPNV12OutputType->Release();
		pColorDSPNV12OutputType = nullptr;
	}

	if (pResizeDSPOutputType)
	{
		pResizeDSPOutputType->Release();
		pResizeDSPOutputType = nullptr;
	}

	CLSID* pCLSIDs;
	UINT32 results_count;
	IMFActivate** results;
	//Not using right now to see all types...
	MFT_REGISTER_TYPE_INFO input_encoderInfo;
	input_encoderInfo.guidMajorType = MFMediaType_Video;
	input_encoderInfo.guidSubtype = MFVideoFormat_NV12;
	//Not using right now to see all types...
	MFT_REGISTER_TYPE_INFO output_encoderInfo;
	output_encoderInfo.guidMajorType = MFMediaType_Video;
	output_encoderInfo.guidSubtype = MFVideoFormat_H264;
	// H.264 Encoder class id is not exposed, so we have to enumerate	
	//On the Dell, this returns none
	hr = MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER, MFT_ENUM_FLAG_HARDWARE, NULL,&output_encoderInfo, &results, &results_count);
	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't enumerate video encoders.");
	}
	if (results_count <= 0) {
		TRM_utils::console("No hardware H.264 encoder found. Trying software.");
		hr = MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER, MFT_ENUM_FLAG_ALL, NULL, &output_encoderInfo, &results, &results_count);
		if (hr != S_OK)
		{
			TRM_utils::console("Couldn't enumerate software video encoders.");
		}
		if (results_count <= 0)
		{
			TRM_utils::console("No software H.264 encoder found.");
		}
		else
		{
			TRM_utils::console(TRM_utils::tostring(results_count) + " software encoders found.");
		}
	}
	else
	{
		TRM_utils::console(TRM_utils::tostring(results_count) + " hardware encoders found.");
	}

	//Create H.264 Encoder MFT instance
	if (p_activate_H264transform)
	{
		p_activate_H264transform->ShutdownObject();
		p_activate_H264transform->Release();
		p_activate_H264transform = nullptr;
	}
	if (p_H264transform)
	{
		p_H264transform->Release();
		p_H264transform = nullptr;
	}
	IMFActivate* p_activate_H264transform_backup=nullptr;
	for (UINT32 n = 0; n < results_count; n++)
	{
		//MFT_REGISTER_TYPE_INFO
		bool release_this = true;
		UINT8* inputtypes;
		UINT32 inputtypes_count;
		results[n]->GetAllocatedBlob(MFT_INPUT_TYPES_Attributes, &inputtypes, &inputtypes_count);
		MFT_REGISTER_TYPE_INFO* castinputtypes = (MFT_REGISTER_TYPE_INFO*)(inputtypes);
		for (int m = 0; m < inputtypes_count / sizeof(MFT_REGISTER_TYPE_INFO); m++)
		{
			//TRM_utils::console(TRM_utils::tostring(n) + "." + TRM_utils::tostring(m) + ":" + VideoSubtype_to_String(castinputtypes[m].guidSubtype));
			if (castinputtypes[m].guidSubtype == streams[stream_index].media_subtype)
			{
				TRM_utils::console("H.264 encoder matching selected input type of " + VideoSubtype_to_String(castinputtypes[m].guidSubtype) + " detected. Selecting encoder.");
				p_activate_H264transform = results[n];
				release_this = false;
			}
			else if (castinputtypes[m].guidSubtype == MFVideoFormat_YV12)
			{
				p_activate_H264transform_backup = results[n];
				release_this = false;
			}
		}
		if (release_this)
		{
			results[n]->Release();
			results[n] = nullptr;
		}
		CoTaskMemFree(inputtypes);
	}
	CoTaskMemFree(results);

	if (p_activate_H264transform == nullptr)
	{
		TRM_utils::console("Match for desired format " + VideoSubtype_to_String(streams[stream_index].media_subtype) + " not found.");
		if (p_activate_H264transform_backup != nullptr)
		{
			TRM_utils::console("Defaulting to YV12 to H.264 encoder.");
			TRM_utils::console("A pixel representation transform has not yet be written...");
			p_activate_H264transform = p_activate_H264transform_backup;
		}
		else
		{
			TRM_utils::console("All detected encoders are incompatible.");
		}
	}
	if (p_activate_H264transform != nullptr)
	{
		TRM_utils::console("Creating encoder.");
		hr=p_activate_H264transform->ActivateObject(IID_PPV_ARGS(&p_H264transform));
		if (hr != S_OK)
		{
			TRM_utils::console("Encoder creation failed.");
		}
	}
	else
	{
		TRM_utils::console("No potential encoder found.");
	}

	return retval;
}

bool MF_Grabber::CreateD3DDevice()
{
	std::map<D3D_FEATURE_LEVEL, std::string> m;
	m[D3D_FEATURE_LEVEL_11_1] = "11.1";
	m[D3D_FEATURE_LEVEL_11_0] = "11.0";
	m[D3D_FEATURE_LEVEL_10_1] = "10.1";
	m[D3D_FEATURE_LEVEL_10_0] = "10.0";
	m[D3D_FEATURE_LEVEL_9_3] = "9.3";
	m[D3D_FEATURE_LEVEL_9_2] = "9.2";
	m[D3D_FEATURE_LEVEL_9_1] = "9.1";

	D3D_FEATURE_LEVEL MaxSupportedFeatureLevel = D3D_FEATURE_LEVEL_11_0;
	D3D_FEATURE_LEVEL FeatureLevels[] = {
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
		D3D_FEATURE_LEVEL_10_1,
		D3D_FEATURE_LEVEL_10_0,
		D3D_FEATURE_LEVEL_9_3,
		D3D_FEATURE_LEVEL_9_2,
		D3D_FEATURE_LEVEL_9_1
	};

	// Create the swap chain, Direct3D device, and Direct3D device context.
	HRESULT hr = D3D11CreateDevice(
		NULL,
		D3D_DRIVER_TYPE_HARDWARE,
		NULL,
		0,
		FeatureLevels, 
		ARRAYSIZE(FeatureLevels),
		D3D11_SDK_VERSION,
		&dev,
		&MaxSupportedFeatureLevel, 
		&devcontext);
	if (hr!=S_OK)
	{
		TRM_utils::console("Device creation failed.");
		return false;
	}

	TRM_utils::console("D3D feature level is " + m.at(dev->GetFeatureLevel()));

	if (dev->GetFeatureLevel() < D3D_FEATURE_LEVEL_10_1)
	{
		TRM_utils::console("Feature levels less than 10.1 are unlikely to allow hardware accelerated video processing. Streaming will likely fail.");
	}
	else
	{
		ID3D11VideoDevice* p_vd = nullptr;
		dev->QueryInterface<ID3D11VideoDevice>(&p_vd);
	}

	//hr = DXVA2CreateVideoService(dev, IID_PPV_ARGS(&p_DXvp));
	if (hr != S_OK)
	{
		TRM_utils::console("Video service creation failed.");
		return false;
	}

	return true;
}

bool MF_Grabber::GetImage_NV12(std::vector<unsigned char>* databuffer)
{
	sw_grab.start();
	bool retval = true;

	DWORD streamIndex, flags;
	LONGLONG llTimeStamp;

	IMFSample* pconvertedsample = nullptr;
	IMFSample* presizedsample = nullptr;
	IMFMediaBuffer* pmedbuf = nullptr;
	IMFMediaBuffer* pmedbuf2 = nullptr;
	IMFSample* pSample;

	HRESULT hr = pReader->ReadSample(
		streams[stream_index].index,//MF_SOURCE_READER_FIRST_VIDEO_STREAM, //setting this to stream_index doesn't work. MF_SOURCE_READER_ANY_STREAM,    // Stream index.
		0,                              // Flags.
		&streamIndex,                   // Receives the actual stream index. This isn't the same as the types that are enumerated above...
		&flags,                         // Receives status flags.
		&llTimeStamp,                   // Receives the time stamp
		&pSample                        // Receives the sample or NULL.
	);

	if (FAILED(hr))
	{
		retval = false;
	}

	if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
	{
		TRM_utils::console("Reached end of stream.");
		retval = false;
	}
	if (flags & MF_SOURCE_READERF_NEWSTREAM)
	{
		TRM_utils::console("Reached new stream.");
	}
	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		TRM_utils::console("Native type changed.");
	}
	if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)
	{
		TRM_utils::console("Current type changed.");
	}
	if (flags & MF_SOURCE_READERF_STREAMTICK)
	{
		TRM_utils::console("Stream tick..");
	}

	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		// The format changed. Reconfigure the decoder.
		TRM_utils::console("Format changed. Reconfiguring decoder.");
		if (!InitializeStream(stream_index))
		{
			TRM_utils::console("Decoder reconfiguration failed.");
			retval = false;
		}
	}

	if (pSample == nullptr)
	{
		retval = false;
	}
	else
	{
		MFT_OUTPUT_DATA_BUFFER pNV12data;
		/*
		DWORD len;
		p2DBuffer->GetContiguousLength(&len);

		if (rawimagedata.size() != (size_t)len)
		{
		rawimagedata.resize(len);
		}
		*/

		//Pixel format conversion
		if (streams[stream_index].media_subtype != MFVideoFormat_NV12)
		{

			hr = MFCreateSample(&pconvertedsample);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = MFCreate2DMediaBuffer(GetImageWidth(), GetImageHeight(), MFVideoFormat_NV12.Data1, false, &pmedbuf);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = pconvertedsample->AddBuffer(pmedbuf);
			if (hr != S_OK)
			{
				retval = false;
			}

			
			pNV12data.dwStreamID = 0;
			pNV12data.dwStatus = 0;
			pNV12data.pEvents = NULL;
			pNV12data.pSample = pconvertedsample;

			DWORD dwDSPStatus = 0;
			//IMFSample* pIYUVSample = NULL;
			MFT_INPUT_STREAM_INFO info;
			hr = m_p_to_NV12DSP->GetInputStreamInfo(0, &info);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = m_p_to_NV12DSP->ProcessInput(0, pSample, 0); //Will provide only one sample, every next call will result in MF_E_NOTACCEPTING
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = m_p_to_NV12DSP->ProcessOutput(0, 1, &pNV12data, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
			if (hr != S_OK)
			{
				retval = false;
			}
		}
		else
		{
			pNV12data.pSample = pSample;
		}

		MFT_OUTPUT_DATA_BUFFER presizeddata;

		if (resize_ratio > 1)
		{

			hr = MFCreateSample(&presizedsample);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = MFCreate2DMediaBuffer(GetResizedImageWidth(), GetResizedImageHeight(), MFVideoFormat_NV12.Data1, true, &pmedbuf2);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = presizedsample->AddBuffer(pmedbuf2);
			if (hr != S_OK)
			{
				retval = false;
			}

			presizeddata.dwStreamID = 0;
			presizeddata.dwStatus = 0;
			presizeddata.pEvents = NULL;
			presizeddata.pSample = presizedsample;

			hr = m_pSizeDSP->ProcessInput(0, pNV12data.pSample, 0);
			if (hr != S_OK)
			{
				retval = false;
			}

			DWORD dwDSPStatus = 0;
			hr = m_pSizeDSP->ProcessOutput(0, 1, &presizeddata, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
			if (hr != S_OK)
			{
				retval = false;
			}

		}
		else
		{
			presizeddata.pSample = pNV12data.pSample;
		}		

		//if (!decode(databuffer, pSample, MFVideoFormat_RGB24,GetImageWidth(),GetImageHeight())) //this has been changed but still isn't as fast
		//if (!decode(databuffer, pRGB32data.pSample, MFVideoFormat_RGB32,GetImageWidth(),GetImageHeight())) //YES this works!!
		sw_decode.start();
		if (!decode(databuffer, presizeddata.pSample, MFVideoFormat_NV12, GetResizedImageWidth(), GetResizedImageHeight())) //YES this works!!
		{
			TRM_utils::console("Contiguous buffer copy failed.");
			retval = false;
		}
		sw_decode.stop();
	}


	if (pSample)
	{
		pSample->Release();
		pSample = nullptr;
	}
	if (pconvertedsample)
	{
		pconvertedsample->Release();
		pconvertedsample = nullptr;
	}
	if (presizedsample)
	{
		presizedsample->Release();
		presizedsample = nullptr;
	}
	if (pmedbuf)
	{
		pmedbuf->Release();
		pmedbuf = nullptr;
	}
	if (pmedbuf2)
	{
		pmedbuf2->Release();
		pmedbuf2 = nullptr;
	}

	sw_grab.stop();

	//TRM_utils::console("Grab(" + TRM_utils::tostring(sw_grab.elapsed())
		//+ ") Decode(" + TRM_utils::tostring(sw_decode.elapsed())
		//+ ")");

	sw_grab.reset();
	sw_decode.reset();
	return retval;
}

bool MF_Grabber::GetImage_B8G8R8X8(std::vector<ImageStream_TCPConstants::pixel_b8g8r8a8>* databuffer)
{
	sw_grab.start();
	bool retval = true;

	DWORD streamIndex, flags;
	LONGLONG llTimeStamp;
	
	IMFSample* pconvertedsample=nullptr;
	IMFSample* presizedsample = nullptr;
	IMFMediaBuffer* pmedbuf = nullptr;
	IMFMediaBuffer* pmedbuf2 = nullptr;
	IMFSample* pSample;
	
	HRESULT hr = pReader->ReadSample(
		streams[stream_index].index,//MF_SOURCE_READER_FIRST_VIDEO_STREAM, //setting this to stream_index doesn't work. MF_SOURCE_READER_ANY_STREAM,    // Stream index.
		0,                              // Flags.
		&streamIndex,                   // Receives the actual stream index. This isn't the same as the types that are enumerated above...
		&flags,                         // Receives status flags.
		&llTimeStamp,                   // Receives the time stamp
		&pSample                        // Receives the sample or NULL.
	);

	if (FAILED(hr))
	{
		retval = false;
	}

	if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
	{
		TRM_utils::console("Reached end of stream.");
		retval = false;
	}
	if (flags & MF_SOURCE_READERF_NEWSTREAM)
	{
		TRM_utils::console("Reached new stream.");
	}
	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		TRM_utils::console("Native type changed.");
	}
	if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)
	{
		TRM_utils::console("Current type changed.");
	}
	if (flags & MF_SOURCE_READERF_STREAMTICK)
	{
		TRM_utils::console("Stream tick..");
	}

	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		// The format changed. Reconfigure the decoder.
		TRM_utils::console("Format changed. Reconfiguring decoder.");
		if (!InitializeStream(stream_index))
		{
			TRM_utils::console("Decoder reconfiguration failed.");
			retval = false;
		}
	}

	if (pSample == nullptr)
	{
		retval = false;
	}
	else
	{
		/*
		DWORD len;
		p2DBuffer->GetContiguousLength(&len);

		if (rawimagedata.size() != (size_t)len)
		{
			rawimagedata.resize(len);
		}
		*/

		
		hr = MFCreateSample(&pconvertedsample);
		if (hr != S_OK)
		{
			retval = false;
		}
		
		hr=MFCreate2DMediaBuffer(GetImageWidth(), GetImageHeight(), MFVideoFormat_RGB32.Data1, true, &pmedbuf);
		if (hr != S_OK)
		{
			retval = false;
		}

		hr = pconvertedsample->AddBuffer(pmedbuf);
		if (hr != S_OK)
		{
			retval = false;
		}

		MFT_OUTPUT_DATA_BUFFER pRGB32data;
		pRGB32data.dwStreamID = 0;
		pRGB32data.dwStatus = 0;
		pRGB32data.pEvents = NULL;
		pRGB32data.pSample = pconvertedsample;


		hr = MFCreateSample(&presizedsample);
		if (hr != S_OK)
		{
			retval = false;
		}

		hr = MFCreate2DMediaBuffer(GetResizedImageWidth(), GetResizedImageHeight(), MFVideoFormat_RGB32.Data1, true, &pmedbuf2);
		if (hr != S_OK)
		{
			retval = false;
		}

		hr = presizedsample->AddBuffer(pmedbuf2);
		if (hr != S_OK)
		{
			retval = false;
		}


		MFT_OUTPUT_DATA_BUFFER presizeddata;
		presizeddata.dwStreamID = 0;
		presizeddata.dwStatus = 0;
		presizeddata.pEvents = NULL;
		presizeddata.pSample = presizedsample;


		DWORD dwDSPStatus = 0;
		//IMFSample* pIYUVSample = NULL;
		MFT_INPUT_STREAM_INFO info;
		hr = m_p_to_RGB32DSP->GetInputStreamInfo(0, &info);
		if (hr != S_OK)
		{
			retval = false;
		}

		hr = m_p_to_RGB32DSP->ProcessInput(0, pSample, 0); //Will provide only one sample, every next call will result in MF_E_NOTACCEPTING
		if (hr != S_OK)
		{
			retval = false;
		}
		
		hr = m_p_to_RGB32DSP->ProcessOutput(0, 1, &pRGB32data, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
		if (hr != S_OK)
		{
			retval = false;
		}

		if (resize_ratio > 1)
		{
			hr = m_pSizeDSP->ProcessInput(0, pRGB32data.pSample, 0);
			if (hr != S_OK)
			{
				retval = false;
			}

			hr = m_pSizeDSP->ProcessOutput(0, 1, &presizeddata, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
			if (hr != S_OK)
			{
				retval = false;
			}
		}
		else
		{
			presizeddata = pRGB32data;
		}

		//if (!decode(databuffer, pSample, MFVideoFormat_RGB24,GetImageWidth(),GetImageHeight())) //this has been changed but still isn't as fast
		//if (!decode(databuffer, pRGB32data.pSample, MFVideoFormat_RGB32,GetImageWidth(),GetImageHeight())) //YES this works!!
		sw_decode.start();
		if (!decode(databuffer, presizeddata.pSample, MFVideoFormat_RGB32,GetResizedImageWidth(),GetResizedImageHeight())) //YES this works!!
		{
			TRM_utils::console("Contiguous buffer copy failed.");
			retval = false;
		}
		sw_decode.stop();
	}

	
	if (pSample)
	{
		pSample->Release();
		pSample = nullptr;
	}
	if (pconvertedsample)
	{
		pconvertedsample->Release();
		pconvertedsample = nullptr;
	}
	if (presizedsample)
	{
		presizedsample->Release();
		presizedsample = nullptr;
	}
	if (pmedbuf)
	{
		pmedbuf->Release();
		pmedbuf = nullptr;
	}
	if (pmedbuf2)
	{
		pmedbuf2->Release();
		pmedbuf2 = nullptr;
	}

	sw_grab.stop();

	TRM_utils::console("Grab(" + TRM_utils::tostring(sw_grab.elapsed())
		+ ") Decode(" + TRM_utils::tostring(sw_decode.elapsed())
		+ ")");

	sw_grab.reset();
	sw_decode.reset();
	return retval;
}

unsigned int MF_Grabber::GetImageWidth()
{
	return streams[stream_index].output_dimensions[0];
}

unsigned int MF_Grabber::GetImageHeight()
{
	return streams[stream_index].output_dimensions[1];
}

unsigned int MF_Grabber::GetImagePixelCount()
{
	return GetImageWidth()*GetImageHeight();
}

unsigned int MF_Grabber::GetResizedImageWidth()
{
	int retval = GetImageWidth() / resize_ratio;
	retval += retval % 2;
	return retval;
}

unsigned int MF_Grabber::GetResizedImageHeight()
{
	int retval = GetImageHeight() / resize_ratio;
	retval += retval % 2;
	return retval;
}

unsigned int MF_Grabber::GetResizedImagePixelCount()
{
	return GetResizedImageHeight()*GetResizedImageWidth();
}

float MF_Grabber::GetMaxFrameRate()
{
	return streams[stream_index].output_max_framerate;
}

void MF_Grabber::SetScaleRatio(int ratio)
{
	resize_ratio = ratio;
}
