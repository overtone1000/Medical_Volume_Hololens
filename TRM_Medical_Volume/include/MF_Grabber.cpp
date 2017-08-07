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

bool MF_Grabber::InitializeH264Encoder()
{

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

	bool encoder_created = false;
	
	// H.264 Encoder class id is not exposed, so we have to enumerate	
	//On the Dell, this returns none
	HRESULT hr = MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER, MFT_ENUM_FLAG_HARDWARE, NULL, &output_encoderInfo, &results, &results_count);
	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't enumerate hardware video encoders.");
	}
	if (results_count <= 0) {
		TRM_utils::console("No hardware H.264 encoder found. Trying software.");
	}
	else
	{
		TRM_utils::console(TRM_utils::tostring(results_count) + " hardware encoders found.");
		encoder_created = CreateH264Transform(results, results_count);
	}
	for (UINT32 n = 0; n < results_count; n++)
	{
		results[n]->ShutdownObject();
		results[n]->Release();
		results[n] = nullptr;
	}
	CoTaskMemFree(results);

	if (!encoder_created)
	{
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
			encoder_created = CreateH264Transform(results, results_count);
		}
		for (UINT32 n = 0; n < results_count; n++)
		{
			results[n]->ShutdownObject();
			results[n]->Release();
			results[n] = nullptr;
		}
		CoTaskMemFree(results);
	}

	if (!encoder_created)
	{
		return false;
	}

	bool parameters_set_without_error = true;

	IMFMediaType* p_H264_InputType;
	hr = MFCreateMediaType(&p_H264_InputType);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error creating media type.");
		parameters_set_without_error = false;
	}
	streams[stream_index].mediatype->CopyAllItems(p_H264_InputType);

	hr = p_H264_InputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting major type.");
		parameters_set_without_error = false;
	}
	hr = p_H264_InputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting subtype.");
		parameters_set_without_error = false;
	}
	
	IMFMediaType* p_H264_OutputType;
	hr = MFCreateMediaType(&p_H264_OutputType);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error creating media type.");
		parameters_set_without_error = false;
	}
	streams[stream_index].mediatype->CopyAllItems(p_H264_OutputType);
	
	hr = p_H264_OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting major type.");
		parameters_set_without_error = false;
	}
	hr = p_H264_OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting subtype.");
		parameters_set_without_error = false;
	}
	
	UINT32 bitrate;
	bitrate = streams[stream_index].output_max_framerate*GetResizedImagePixelCount() * 12; //NV12 bitrate
	hr = p_H264_OutputType->SetUINT32(MF_MT_AVG_BITRATE, bitrate);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting bitrate.");
		parameters_set_without_error = false;
	}
	
	UINT64 frame_rate;
	hr = streams[stream_index].mediatype->GetUINT64(MF_MT_FRAME_RATE, &frame_rate);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error getting framerate.");
		parameters_set_without_error = false;
	}
	hr = p_H264_OutputType->SetUINT64(MF_MT_FRAME_RATE, frame_rate);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting framerate.");
		parameters_set_without_error = false;
	}

	MFSetAttributeSize(p_H264_OutputType, MF_MT_FRAME_SIZE, GetResizedImageWidth(), GetResizedImageHeight());
	
	UINT32 interlace_mode = MFVideoInterlaceMode::MFVideoInterlace_Progressive;
	hr = p_H264_OutputType->SetUINT32(MF_MT_INTERLACE_MODE, interlace_mode);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting interlaced mode to progressive.");
		parameters_set_without_error = false;
	}

	UINT32 mpeg2_profile = eAVEncH264VProfile::eAVEncH264VProfile_Base;
	hr = p_H264_OutputType->SetUINT32(MF_MT_MPEG2_PROFILE, mpeg2_profile);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting encoding profile.");
		parameters_set_without_error = false;
	}

	hr = p_H264transform->SetOutputType(0, p_H264_OutputType, 0);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting output type.");
		parameters_set_without_error = false;
	}

	//For now, just convert to NV12 and then to H264
	//hr = p_H264transform->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = p_H264transform->SetInputType(0, p_H264_InputType, 0);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting input type.");
		parameters_set_without_error = false;
	}

	ICodecAPI* p_H264transformCodecAPI;
	hr = p_H264transform->QueryInterface<ICodecAPI>(&p_H264transformCodecAPI);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error getting codec API interface.");
		parameters_set_without_error = false;
	}
	VARIANT latencymode;
	latencymode.boolVal = VARIANT_TRUE;
	latencymode.vt = VT_BOOL;
	GUID latguid = CODECAPI_AVLowLatencyMode;
	hr=p_H264transformCodecAPI->SetValue(&latguid, &latencymode);
	if (hr != S_OK)
	{
		TRM_utils::debug("Error setting latency mode.");
		parameters_set_without_error = false;
	}

	return true;
}

bool MF_Grabber::CreateH264Transform(IMFActivate** results, UINT32 results_count)
{
	bool retval = false;

	//Create H.264 Encoder MFT instance
	if (p_H264transform)
	{
		p_H264transform->Release();
		p_H264transform = nullptr;
	}

	for (UINT32 n = 0; n < results_count; n++)
	{
		//MFT_REGISTER_TYPE_INFO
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
				HRESULT hr = results[n]->ActivateObject(IID_PPV_ARGS(&p_H264transform));
				if (hr != S_OK)
				{
					TRM_utils::console("Encoder creation failed.");
				}
				else
				{
					TRM_utils::console("Encoder creation successful.");
					retval = true;
					n = results_count;
					break;
				}
			}
		}
		
		CoTaskMemFree(inputtypes);
	}

	return retval;
}

bool MF_Grabber::sample_to_array_H264(std::vector<unsigned char>* databuffer, IMFSample * pSample, int size)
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

	BYTE* rawbuffer;
	DWORD length;
	DWORD maxsize = size;
	hr = pBuffer->Lock(&rawbuffer, &maxsize, &length);
	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't lock p2DBuffer");
		retval = false;
	}

	if (databuffer->size() != size)
	{
		databuffer->resize(size);
	}

	databuffer->assign(rawbuffer, rawbuffer + size);

	if (pBuffer)
	{
		pBuffer->Release();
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

	IMFMediaType* pColorDSPNV12OutputType;

	//DSP output MediaType
	hr = MFCreateMediaType(&pColorDSPNV12OutputType);
	streams[stream_index].mediatype->CopyAllItems(pColorDSPNV12OutputType);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);

	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_NV12DSP));
	hr = m_p_to_NV12DSP->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = m_p_to_NV12DSP->SetOutputType(0, pColorDSPNV12OutputType, 0);
	
	if (pColorDSPNV12OutputType)
	{
		pColorDSPNV12OutputType->Release();
		pColorDSPNV12OutputType = nullptr;
	}


	//
	//H.264 Transform Initialization
	//
	InitializeH264Encoder();

	return retval;
}

IMFSample* MF_Grabber::Convert_SourceSample_To_NV12(IMFSample * sample)
{
	MFT_OUTPUT_DATA_BUFFER pNV12data;
	IMFSample* pconvertedNV12sample = nullptr;
	IMFMediaBuffer* pmedbufNV12 = nullptr;

	HRESULT hr = MFCreateSample(&pconvertedNV12sample);
	if (hr != S_OK)
	{
		TRM_utils::console("Error creating sample.");
		return nullptr;
	}

	hr = MFCreate2DMediaBuffer(GetImageWidth(), GetImageHeight(), MFVideoFormat_NV12.Data1, false, &pmedbufNV12);
	if (hr != S_OK)
	{
		TRM_utils::console("Error creating 2D media buffer.");
		return nullptr;
	}

	hr = pconvertedNV12sample->AddBuffer(pmedbufNV12);
	if (hr != S_OK)
	{
		TRM_utils::console("Error adding buffer.");
		return nullptr;
	}

	pNV12data.dwStreamID = 0;
	pNV12data.dwStatus = 0;
	pNV12data.pEvents = NULL;
	pNV12data.pSample = pconvertedNV12sample;

	DWORD dwDSPStatus = 0;
	//IMFSample* pIYUVSample = NULL;
	MFT_INPUT_STREAM_INFO info;
	hr = m_p_to_NV12DSP->GetInputStreamInfo(0, &info);
	if (hr != S_OK)
	{
		TRM_utils::console("Error getting input stream info.");
		return nullptr;
	}

	hr = m_p_to_NV12DSP->ProcessInput(0, sample, 0); //Will provide only one sample, every next call will result in MF_E_NOTACCEPTING
	if (hr != S_OK)
	{
		TRM_utils::console("Error processing input.");
		return nullptr;
	}

	hr = m_p_to_NV12DSP->ProcessOutput(0, 1, &pNV12data, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
	if (hr != S_OK)
	{
		TRM_utils::console("Error processing output.");
		return nullptr;
	}

	
	if (pmedbufNV12)
	{
		pmedbufNV12->Release();
		pmedbufNV12 = nullptr;
	}

	return pNV12data.pSample;
}

int MF_Grabber::Get_H264_Stream_Size()
{
	MFT_OUTPUT_STREAM_INFO StreamInfo;

	HRESULT hr = p_H264transform->GetOutputStreamInfo(0, &StreamInfo);
	if (hr != S_OK)
	{
		TRM_utils::console("Error getting output stream info."); return -1;
	}
	return StreamInfo.cbSize;
}

IMFSample* MF_Grabber::Convert_NV12Sample_To_H264(IMFSample * sample, int streamsize)
{
	MFT_OUTPUT_DATA_BUFFER pH264data;
	IMFSample* pH264sample;
	IMFMediaBuffer* pmedbufH264 = nullptr;
	

	HRESULT hr = MFCreateSample(&pH264sample);
	if (hr != S_OK)
	{
		TRM_utils::console("Error creating sample."); return nullptr;
	}

	hr = MFCreateMemoryBuffer(streamsize, &pmedbufH264);
	if (hr != S_OK)
	{
		TRM_utils::console("Error creating memory buffer."); return nullptr;
	}

	hr = pH264sample->AddBuffer(pmedbufH264);
	if (hr != S_OK)
	{
		TRM_utils::console("Error adding buffer."); return nullptr;
	}

	pH264data.dwStreamID = 0;
	pH264data.dwStatus = 0;
	pH264data.pEvents = NULL;
	pH264data.pSample = pH264sample;

	DWORD dwDSPStatus = 0;
	//IMFSample* pIYUVSample = NULL;
	MFT_INPUT_STREAM_INFO info;
	hr = p_H264transform->GetInputStreamInfo(0, &info);
	if (hr != S_OK)
	{
		TRM_utils::console("Error getting input stream info."); return nullptr;
	}

	hr = p_H264transform->ProcessInput(0, sample, 0);
	if (hr != S_OK)
	{
		TRM_utils::console("Error processing input."); return nullptr;
	}

	hr = p_H264transform->ProcessOutput(0, 1, &pH264data, &dwDSPStatus);
	if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT)
	{
		TRM_utils::console("Building H.264 buffer.");
		return nullptr;
	}
	else if (hr != S_OK)
	{
		TRM_utils::console("Error processing output.");
		return nullptr;
	}

	if (pmedbufH264)
	{
		pmedbufH264->Release();
		pmedbufH264 = nullptr;
	}

	return pH264data.pSample;	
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

int MF_Grabber::Get_Frame_Size()
{
	switch (output_format)
	{
	case NV12:
		return ceil(1.5*GetResizedImagePixelCount());
	case H264:
		return Get_H264_Stream_Size();
	default:
		return -1;
	}
}

bool MF_Grabber::SampleImage()
{
	sw_grab.start();

	DWORD streamIndex, flags;
	LONGLONG llTimeStamp;

	IMFSample* psourcesample=nullptr;

	IMFSample* pNV12sample = nullptr;
	IMFSample* pH264sample = nullptr;
	
	sw_read.start();
	HRESULT hr = pReader->ReadSample(
		streams[stream_index].index,//MF_SOURCE_READER_FIRST_VIDEO_STREAM, //setting this to stream_index doesn't work. MF_SOURCE_READER_ANY_STREAM,    // Stream index.
		0,                              // Flags.
		&streamIndex,                   // Receives the actual stream index. This isn't the same as the types that are enumerated above...
		&flags,                         // Receives status flags.
		&llTimeStamp,                   // Receives the time stamp
		&psourcesample                        // Receives the sample or NULL.
	);
	sw_read.stop();

	if (FAILED(hr))
	{
		return false;
	}

	if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
	{
		TRM_utils::console("Reached end of stream.");
		return false;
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
			return false;
		}
	}

	if (psourcesample == nullptr)
	{
		return false;
	}
	else
	{
		//Pixel format conversion
		if (streams[stream_index].media_subtype != MFVideoFormat_NV12)
		{
			pNV12sample = Convert_SourceSample_To_NV12(psourcesample);
		}
		else
		{
			pNV12sample = psourcesample;
			psourcesample = nullptr; //So disposal works at the end of the function.
		}
		
		int streamsize = -1;

		switch (output_format)
		{
		case NV12:
			sw_decode.start();
			data_mutex.lock();
			if (!decode(&asynchronous_data_backbuffer, pNV12sample, MFVideoFormat_NV12, GetResizedImageWidth(), GetResizedImageHeight())) //YES this works!!
			{
				TRM_utils::console("Contiguous buffer copy failed.");
				return false;
			}
			data_mutex.unlock();
			sw_decode.stop();
			break;
		case H264:
			streamsize = Get_H264_Stream_Size();
			pH264sample = Convert_NV12Sample_To_H264(pNV12sample, streamsize);
			if (pH264sample != nullptr) //Not elegant, but while initially buffering, the function returns nullptr
			{
				sw_decode.start();
				data_mutex.lock();
				//asynchronous_data_backbuffer.resize(streamsize);
				if (!sample_to_array_H264(&asynchronous_data_backbuffer, pH264sample, streamsize))
				{
					TRM_utils::console("Error converting sample to array.");
					return nullptr;
				}
				data_mutex.unlock();
				sw_decode.stop();
				TRM_utils::console("Successfully output. Now...do something with it!");
			}
			break;
		default:
			break;
		}
	}


	if (psourcesample)
	{
		psourcesample->Release();
		psourcesample = nullptr;
	}

	if (pNV12sample)
	{
		pNV12sample->Release();
		pNV12sample = nullptr;
	}
	
	if (pH264sample)
	{
		pH264sample->Release();
		pH264sample = nullptr;
	}


	sw_grab.stop();


	//For NV12, it's all read...
	//TRM_utils::console("Grab(" + TRM_utils::tostring(sw_grab.elapsed()) + ") Read (" + TRM_utils::tostring(sw_read.elapsed()) + ") Decode(" + TRM_utils::tostring(sw_decode.elapsed()) + ")");

	sw_grab.reset();
	sw_read.reset();
	sw_decode.reset();

	return true;
}

void MF_Grabber::SetScaleRatio(int ratio)
{
	resize_ratio = ratio;
}

void MF_Grabber::Start_Asynchronous_Acquisition(ImageStream_OutputFormat outputformat)
{
	continue_asynchronous_image_acquisition = false;
	if (asynchronous_image_acquisition_thread.joinable())
	{
		asynchronous_image_acquisition_thread.join();
	}

	this->output_format = outputformat;

	data_mutex.lock();
	asynchronous_data_frontbuffer.resize(Get_Frame_Size());
	asynchronous_data_backbuffer.resize(asynchronous_data_frontbuffer.size());
	data_mutex.unlock();
	
	continue_asynchronous_image_acquisition = true;
	asynchronous_image_acquisition_thread = std::thread(&MF_Grabber::Asynchronous_Acquisition, this);
}

bool MF_Grabber::New_Asynchronous_Image_Available()
{
	return asynchronous_image_available;
}

std::vector<unsigned char>* MF_Grabber::GetCurrentImageData()
{
	data_mutex.lock();
	asynchronous_data_frontbuffer=asynchronous_data_backbuffer;
	data_mutex.unlock();

	asynchronous_image_available = false;
	return &asynchronous_data_frontbuffer;
}

void MF_Grabber::Asynchronous_Acquisition()
{
	asynchronous_image_available = false;
	while (continue_asynchronous_image_acquisition)
	{
		if (SampleImage())
		{
			asynchronous_image_available = true;
		}
	}
}