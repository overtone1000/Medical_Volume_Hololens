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
		TRM_utils::console("Device index provided in invalid. An integer from 0 to " + TRM_utils::tostring(devicecount-1) + " was expected.");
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

bool MF_Grabber::decode(std::vector<ImageStream_TCPConstants::pixel_b8g8r8a8>* databuffer, IMFSample* pSample, GUID sample_format)
{
	sw_decode.start();
	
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

	if (databuffer->size() != GetImagePixelCount())
	{
		databuffer->resize(GetImagePixelCount());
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
		float maxbyte = (float)UINT8_MAX;
		BYTE* raw;
		int dbi;
		int rbi_y;
		ImageStream_TCPConstants::pixel_b8g8r8a8 color;
		color.a = 1.0;
		/*
		sw_testcompare.start();
		for (int n = 0; n < GetImagePixelCount(); n++)
		{

		}
		sw_testcompare.stop();
		*/
		sw_iteration.start();
		for (int y = 0; y < GetImageHeight(); y++)
		{
			rbi_y = y*rbpitch;
			for (int x = 0; x < GetImageWidth(); x++)
			{
				dbi = x + y*GetImageWidth();
				raw = rawbuffer + rbi_y + x * 3;

				memcpy(&color, raw, 3);
				(*databuffer)[dbi] = color;
			}
		}
		sw_iteration.stop();
	}
	else if (sample_format == MFVideoFormat_RGB32)
	{
		sw_iteration.start();

		void* pDest;
		void* pSource;

		for (int y = 0; y < GetImageHeight(); y++)
		{			
			pDest = &((*databuffer)[y*GetImageWidth()]);
			pSource = rawbuffer + y*rbpitch;
			memcpy(pDest, pSource, GetImageWidth() * 4);
		}
		sw_iteration.stop();

		//Works but very slow!
		/*
		float maxbyte = (float)UINT8_MAX;
		BYTE* raw;
		int dbi;
		int rbi_y;
		ImageStream_TCPConstants::pixel_b8g8r8a8 color;
		color.a = 1.0;
		
		sw_iteration.start();
		for (int y = 0; y < GetImageHeight(); y++)
		{
			rbi_y = y*rbpitch;
			for (int x = 0; x < GetImageWidth(); x++)
			{
				dbi = x + y*GetImageWidth();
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
		retval= false;
	}
	
	if (pBuffer)
	{
		pBuffer->Release();
	}
	if (p2DBuffer)
	{
		p2DBuffer->Release();
	}

	sw_decode.stop();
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
			hr = pType->GetUINT64(MF_MT_FRAME_SIZE, &framerate);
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
				std::string consolestr;
				consolestr += TRM_utils::tostring(number) + ". " + "Stream=" + TRM_utils::tostring(it->index)+" ";
				number++;

				if (mt == MFVideoFormat_RGB8)
				{
					consolestr += "RGB8";
				}
				else if (mt == MFVideoFormat_RGB24)
				{
					consolestr += "RGB24";
				}
				else if (mt == MFVideoFormat_RGB32)
				{
					consolestr += "RGB32";
				}
				else if (mt == MFVideoFormat_RGB555)
				{
					consolestr += "RGB5";
				}
				else if (mt == MFVideoFormat_RGB565)
				{
					consolestr += "RGB565";
				}
				else if (mt == MFVideoFormat_RGB8)
				{
					consolestr += "RGB8";
				}
				else
				{
					BOOL compressed;
					it->mediatype->IsCompressedFormat(&compressed);
					if (compressed)
					{
						consolestr += "Other compressed subtype";
					}
					else
					{
						consolestr += "Other uncompressed subtype";
					}
					break;
				}
				consolestr += ": ";

				
				consolestr += "Framesize=" + TRM_utils::tostring(it->output_dimensions[0]) + "x" + TRM_utils::tostring(it->output_dimensions[1]) + " ";
				
				consolestr += "Framerate=" + TRM_utils::tostring(it->output_max_framerate) + "(fps)";

				UINT32 bitrate;
				hr = it->mediatype->GetUINT32(MF_MT_AVG_BITRATE, &bitrate);
				if (hr == S_OK)
				{
					consolestr += "Bitrate=" + TRM_utils::tostring(bitrate) + "(bps) ";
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

	IMFMediaType* pType;
	/*
	
	// Define the output type.
	hr = MFCreateMediaType(&pType);
	if (FAILED(hr))
	{
		TRM_utils::console("Failed in creation of output type.");
		retval = false;
	}

	//hr = streams[stream_index].mediatype->CopyAllItems(pType);
	if (FAILED(hr))
	{
		TRM_utils::console("Media type copy failed.");
		retval = false;
	}
	
	hr = pType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	if (FAILED(hr))
	{
		TRM_utils::console("Failed in setting output major type.");
		retval = false;
	}
	hr = pType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB8);
	if (FAILED(hr))
	{
		TRM_utils::console("Failed in setting output minor type.");
		retval = false;
	}

	hr = pReader->SetCurrentMediaType(streams[stream_index].index, NULL, pType);
	if (hr != S_OK) 
	{
		TRM_utils::console("Couldn't set media type.");
		retval = false;
	}

	IMFMediaType* pTypeResult;
	hr=pReader->GetCurrentMediaType(streams[stream_index].index, &pTypeResult);
	if (hr != S_OK)
	{
		TRM_utils::console("Media type check failed.");
		retval = false;
	}

	UINT64 framesize;
	hr = pTypeResult->GetUINT64(MF_MT_FRAME_SIZE, &framesize);
	if (hr == S_OK)
	{
		UINT32* framesizes = (UINT32*)&framesize;
		image_width = framesizes[1];
		image_height = framesizes[0];
		TRM_utils::console("Frame dimensions = " + TRM_utils::tostring(image_width) + "x" + TRM_utils::tostring(image_height));
	}

	UINT64 framerate;
	hr = pTypeResult->GetUINT64(MF_MT_FRAME_SIZE, &framerate);
	if (hr == S_OK)
	{
		UINT32* framerates = (UINT32*)&framerate;
		max_framerate = (float)framerates[1] / (float)framerates[0];
		TRM_utils::console("Frame rate = " + TRM_utils::tostring(max_framerate) + " fps");
	}


	if (pTypeResult)
	{
	pTypeResult->Release();
	pTypeResult = nullptr;
	}

	

	*/

	//DSP input MediaType
	/*
	hr = MFCreateMediaType(&m_pInputMediaType);
	hr = m_pInputMediaType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = m_pInputMediaType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
	hr = m_pInputMediaType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
	hr = MFSetAttributeSize(m_pInputMediaType, MF_MT_FRAME_SIZE, m_pStreamParams->StreamWidth, m_pStreamParams->StreamHeight);
	hr = MFSetAttributeRatio(m_pInputMediaType, MF_MT_FRAME_RATE, m_pStreamParams->StreamFramerate, 1);
	hr = MFSetAttributeRatio(m_pInputMediaType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
	*/
	//DSP output MediaType
	hr = MFCreateMediaType(&pType);
	streams[stream_index].mediatype->CopyAllItems(pType);
	hr = pType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);

	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_pColorDSP));
	hr = m_pColorDSP->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = m_pColorDSP->SetOutputType(0, pType, 0);

	if (pType)
	{
		pType->Release();
		pType = nullptr;
	}

	return retval;
}

bool MF_Grabber::GetImage(std::vector<ImageStream_TCPConstants::pixel_b8g8r8a8>* databuffer)
{
	sw_grab.start();
	bool retval = true;

	DWORD streamIndex, flags;
	LONGLONG llTimeStamp;
	
	IMFSample* pconvertedsample=nullptr;
	IMFMediaBuffer* pmedbuf = nullptr;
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
		
		DWORD dwDSPStatus = 0;
		//IMFSample* pIYUVSample = NULL;
		MFT_INPUT_STREAM_INFO info;
		hr = m_pColorDSP->GetInputStreamInfo(0, &info);
		if (hr != S_OK)
		{
			retval = false;
		}

		hr = m_pColorDSP->ProcessInput(0, pSample, 0); //Will provide only one sample, every next call will result in MF_E_NOTACCEPTING
		if (hr != S_OK)
		{
			retval = false;
		}
		
		hr = m_pColorDSP->ProcessOutput(0, 1, &pRGB32data, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
		if (hr != S_OK)
		{
			retval = false;
		}

		//if (!decode(databuffer, pSample, MFVideoFormat_RGB24)) //this works, but is slow
		if (!decode(databuffer, pRGB32data.pSample, MFVideoFormat_RGB32)) //YES this works!!
		{
			TRM_utils::console("Contiguous buffer copy failed.");
			retval = false;
		}
	}

	
	if (pSample)
	{
		pSample->Release();
		pSample = nullptr;
	}
	if (pconvertedsample)
	{
		pconvertedsample->Release();
	}
	if (pmedbuf)
	{
		pmedbuf->Release();
	}

	sw_grab.stop();

	TRM_utils::console("Grab(" + TRM_utils::tostring(sw_grab.elapsed())
		+ ") Decode(" + TRM_utils::tostring(sw_decode.elapsed())
		+ ") Iterations(" + TRM_utils::tostring(sw_iteration.elapsed())
		+ ") TestCompare(" + TRM_utils::tostring(sw_testcompare.elapsed())
		+ ")");

	sw_grab.reset();
	sw_decode.reset();
	sw_iteration.reset();
	sw_testcompare.reset();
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

float MF_Grabber::GetMaxFrameRate()
{
	return streams[stream_index].output_max_framerate;
}
