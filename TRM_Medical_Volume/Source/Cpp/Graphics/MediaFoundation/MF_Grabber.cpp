#include "MF_Grabber.h"

const DXGI_FORMAT MF_Grabber::Uncompressed_DXGI_Format = DXGI_FORMAT_B8G8R8A8_UNORM;
const GUID MF_Grabber::Uncompressed_MF_Format = MFVideoFormat_RGB32; //unfortunately, it doesn't seem that conversion to MFVideoFormat_ARGB32 is compatible.

MF_Grabber::MF_Grabber()
{
	CoInitialize(NULL);
}

MF_Grabber::~MF_Grabber()
{
	CoUninitialize();
	ReleaseResources();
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
		for (int n = 0; n < device_list.size(); n++)
		{
			if (ppDevices[n])
			{
				ppDevices[n]->Release();
				ppDevices[n] = nullptr;
			}
		}
		ppDevices = nullptr;
	}
	device_list.clear();

	if (ppSource)
	{
		(ppSource)->Shutdown();
		(ppSource)->Release();
		(ppSource) = nullptr;
	}

	for (auto it = input_streams.begin(); it != input_streams.end(); it++)
	{
		it->Release();
	}
	input_streams.clear();

	if (p_lastsourcesample_backbuffer)
	{
		p_lastsourcesample_backbuffer->Release();
		p_lastsourcesample_backbuffer = nullptr;
	}
	if (p_lastsourcesample_frontbuffer)
	{
		p_lastsourcesample_frontbuffer->Release();
		p_lastsourcesample_frontbuffer = nullptr;
	}

	if (h_jpegCompressor)
	{
		tjDestroy(h_jpegCompressor);
	}

	if (jpeg_buffer)
	{
		tjFree(jpeg_buffer);
		jpeg_buffer = nullptr;
	}

	MFShutdown();
}

bool MF_Grabber::FindDevices()
{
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
		TRM::Output::console("Device request failed.");
		retval = false;
	}

	unsigned int devicecount;

	// Enumerate the devices,
	if (SUCCEEDED(hr))
	{
		hr = MFEnumDeviceSources(pConfig, &ppDevices, &devicecount);
	}
	else
	{
		TRM::Output::console("Device enumeration failed.");
		retval = false;
	}

	device_list.clear();

	if (devicecount <= 0 )
	{
		TRM::Output::console("No devices found.");
		retval = false;
	}

	pConfig->Release();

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
			device_list.push_back(TRM::Strings::utf8_encode(szFriendlyName));
		}
		CoTaskMemFree(szFriendlyName);
	}

	return retval;
}

std::vector<std::string>* MF_Grabber::GetDeviceList()
{
	return &device_list;
}

std::vector<MF_Grabber::Stream>* MF_Grabber::GetStreamList()
{
	return &input_streams;
}

void MF_Grabber::EnumerateVideoDevicesToConsole()
{	
	int index = 0;
	for (auto it = device_list.begin(); it != device_list.end(); it++)
	{
		TRM::Output::console(TRM::Strings::tostring(index++) + ". " + *it);
	}
}

bool MF_Grabber::InitializeDevice(int device_index)
{	
	if (device_index<0 || device_index>device_list.size()-1)
	{
		TRM::Output::console("Device index provided is invalid. An integer from 0 to " + TRM::Strings::tostring(device_list.size()-1) + " was expected.");
		return false;
	}

	if (!CreateD3DDevice())
	{
		TRM::Output::console("D3D Device creation failed.");
		return false;
	}

	if (!CreateMediaSource(device_index))
	{
		TRM::Output::console("Media source creation failed.");
		return false;
	}

	if (!CreateSourceReader())
	{
		TRM::Output::console("Source reader creation failed.");
		return false;
	}

	if (!FindDeviceStreams())
	{
		TRM::Output::console("No device streams found.");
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
		TRM::Output::console("Could not activate source object.");
		retval = false;
	}
	
	if (retval)
	{
		TRM::Output::console("Media source initialized created.");
	}

	return retval;
}

bool MF_Grabber::CreateSourceReader()
{

	// Initialize_Components the COM runtime.
	HRESULT hr;
	
	//hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	//if (SUCCEEDED(hr))
	//{
		// Initialize_Components the Media Foundation platform.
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
		TRM::Output::console("Source reader created.");
		return true;
	}

}

bool MF_Grabber::CreateTransform(IMFTransform** p_transform, IMFActivate** results, UINT32 results_count)
{
	bool retval = false;

	//Create Encoder MFT instance
	if (*p_transform)
	{
		(*p_transform)->Release();
		*p_transform = nullptr;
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
			//TRM::Output::console(TRM::Strings::tostring(n) + "." + TRM::Strings::tostring(m) + ":" + VideoSubtype_to_String(castinputtypes[m].guidSubtype));
			if (castinputtypes[m].guidSubtype == input_streams[preserved_stream_index].media_subtype)
			{
				TRM::Output::console("Encoder matching selected input type of " + VideoSubtype_to_String(castinputtypes[m].guidSubtype) + " detected. Selecting encoder.");
				HRESULT hr = results[n]->ActivateObject(IID_PPV_ARGS(p_transform));
				if (hr != S_OK)
				{
					TRM::Output::console("Encoder creation failed.");
				}
				else
				{
					TRM::Output::console("Encoder creation successful.");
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
		TRM::Output::console("Couldn't enumerate hardware video encoders.");
	}
	if (results_count <= 0) {
		TRM::Output::console("No hardware H.264 encoder found. Trying software.");
	}
	else
	{
		TRM::Output::console(TRM::Strings::tostring(results_count) + " hardware encoders found.");
		//encoder_created = CreateH264Transform(results, results_count);//
		encoder_created = CreateTransform(&p_H264transform, results, results_count);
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
			TRM::Output::console("Couldn't enumerate software video encoders.");
		}
		if (results_count <= 0)
		{
			TRM::Output::console("No software H.264 encoder found.");
		}
		else
		{
			TRM::Output::console(TRM::Strings::tostring(results_count) + " software encoders found.");
			//encoder_created = CreateH264Transform(results, results_count);
			encoder_created = CreateTransform(&p_H264transform, results, results_count);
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
		TRM::Output::debug("Error creating media type.");
		parameters_set_without_error = false;
	}
	input_streams[preserved_stream_index].mediatype->CopyAllItems(p_H264_InputType);

	hr = p_H264_InputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting major type.");
		parameters_set_without_error = false;
	}
	hr = p_H264_InputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting subtype.");
		parameters_set_without_error = false;
	}
	
	IMFMediaType* p_H264_OutputType;
	hr = MFCreateMediaType(&p_H264_OutputType);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error creating media type.");
		parameters_set_without_error = false;
	}
	input_streams[preserved_stream_index].mediatype->CopyAllItems(p_H264_OutputType);
	
	hr = p_H264_OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting major type.");
		parameters_set_without_error = false;
	}
	hr = p_H264_OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting subtype.");
		parameters_set_without_error = false;
	}
	
	UINT32 bitrate;
	bitrate = input_streams[preserved_stream_index].output_max_framerate*GetResizedImagePixelCount() * 12; //NV12 bitrate
	hr = p_H264_OutputType->SetUINT32(MF_MT_AVG_BITRATE, bitrate);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting bitrate.");
		parameters_set_without_error = false;
	}
	
	UINT64 frame_rate;
	hr = input_streams[preserved_stream_index].mediatype->GetUINT64(MF_MT_FRAME_RATE, &frame_rate);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error getting framerate.");
		parameters_set_without_error = false;
	}
	hr = p_H264_OutputType->SetUINT64(MF_MT_FRAME_RATE, frame_rate);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting framerate.");
		parameters_set_without_error = false;
	}

	MFSetAttributeSize(p_H264_OutputType, MF_MT_FRAME_SIZE, GetResizedImageWidth(), GetResizedImageHeight());
	
	UINT32 interlace_mode = MFVideoInterlaceMode::MFVideoInterlace_Progressive;
	hr = p_H264_OutputType->SetUINT32(MF_MT_INTERLACE_MODE, interlace_mode);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting interlaced mode to progressive.");
		parameters_set_without_error = false;
	}

	UINT32 mpeg2_profile = eAVEncH264VProfile::eAVEncH264VProfile_Base;
	hr = p_H264_OutputType->SetUINT32(MF_MT_MPEG2_PROFILE, mpeg2_profile);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting encoding profile.");
		parameters_set_without_error = false;
	}

	hr = p_H264transform->SetOutputType(0, p_H264_OutputType, 0);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting output type.");
		parameters_set_without_error = false;
	}

	//For now, just convert to NV12 and then to H264
	//hr = p_H264transform->SetInputType(0, streams[stream_index].mediatype, 0);
	hr = p_H264transform->SetInputType(0, p_H264_InputType, 0);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting input type.");
		parameters_set_without_error = false;
	}

	ICodecAPI* p_H264transformCodecAPI;
	hr = p_H264transform->QueryInterface<ICodecAPI>(&p_H264transformCodecAPI);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error getting codec API interface.");
		parameters_set_without_error = false;
	}
	VARIANT latencymode;
	latencymode.boolVal = VARIANT_TRUE;
	latencymode.vt = VT_BOOL;
	GUID latguid = CODECAPI_AVLowLatencyMode;
	hr=p_H264transformCodecAPI->SetValue(&latguid, &latencymode);
	if (hr != S_OK)
	{
		TRM::Output::debug("Error setting latency mode.");
		parameters_set_without_error = false;
	}

	return true;
}

bool MF_Grabber::InitializeJPEGEncoder()
{
	if (h_jpegCompressor)
	{
		tjDestroy(h_jpegCompressor);
	}
	h_jpegCompressor = tjInitCompress();
	return true;
}

bool MF_Grabber::YV12_to_JPEG(IMFSample * p_sample_YV12)
{
	//sw_yv12jpegsample_to_array.start();
	if (!MF_Functions::sample_to_array_uncompressedgeneric(&YV12_buffer, p_sample_YV12, MFVideoFormat_NV12, GetResizedImageWidth(), GetResizedImageHeight())) //YES this works!!
	{
		TRM::Output::console("Contiguous buffer copy failed.");
		return false;
	}
	//sw_yv12jpegsample_to_array.stop();

	//sw_yv12jpegother.start();
	int width = GetResizedImageWidth();
	int height = GetResizedImageHeight();

	int PADDING = 1;

	unsigned char* planes[3];
	planes[0] = YV12_buffer.data();
	planes[2] = planes[0] + width*height;
	planes[1] = planes[2] + width*height/4;

	//jpegcompressortestor.start();

	int result = tjCompressFromYUVPlanes(
		h_jpegCompressor,
		(const unsigned char**)planes,
		width,
		NULL, //trying null empirically
		height,
		TJSAMP_420, //420 should be right for NV12
		&jpeg_buffer,
		&jpeg_buffer_size,
		JPEG_QUALITY,
		TJFLAG_FASTDCT);

	//jpegcompressortestor.stop();
	//TRM::Output::console("JPEG compression took " + TRM::Strings::tostring(jpegcompressortestor.elapsed()) + " ms.");
	//jpegcompressortestor.reset();

	if (result != 0)
	{
		TRM::Output::console("TurboJPEG compression error: " + TRM::Strings::tostring(tjGetErrorStr()));
	}

	//sw_yv12jpegother.stop();

	/*
	//for testing
	std::ofstream file;
	std::string file_path = "C:\\Users\\Tyler\\Desktop\\test.jpg";

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(file_path.c_str()))
	{
		std::remove(file_path.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(file_path, std::fstream::basic_ios::binary);

	file.write((char*)(jpeg_buffer), jpeg_buffer_size);

	//Close when finished
	file.close();
	*/

	return true;
}

void MF_Grabber::SampleLoop()
{
	while (continue_sampling)
	{
		if (paused)
		{
			std::this_thread::yield();
		}
		else
		{
			SampleSource();
		}
	}
}

bool MF_Grabber::SampleSource()
{
	DWORD streamIndex, flags;
	LONGLONG llTimeStamp;

	HRESULT hr = MFCreateSample(&p_lastsourcesample_backbuffer);
	if (hr != S_OK)
	{
		TRM::Output::console("Error creating sample.");
		return false;
	}

	hr = pReader->ReadSample(
		input_streams[preserved_stream_index].index,//MF_SOURCE_READER_FIRST_VIDEO_STREAM, //setting this to stream_index doesn't work. MF_SOURCE_READER_ANY_STREAM,    // Stream index.
		0,                              // Flags.
		&streamIndex,                   // Receives the actual stream index. This isn't the same as the types that are enumerated above...
		&flags,                         // Receives status flags.
		&llTimeStamp,                   // Receives the time stamp
		&p_lastsourcesample_backbuffer                        // Receives the sample or NULL.
	);

	if (FAILED(hr))
	{
		return false;
	}

	if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
	{
		TRM::Output::console("Reached end of stream.");
		return false;
	}
	if (flags & MF_SOURCE_READERF_NEWSTREAM)
	{
		TRM::Output::console("Reached new stream.");
	}
	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		TRM::Output::console("Native type changed.");
	}
	if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)
	{
		TRM::Output::console("Current type changed.");
	}
	if (flags & MF_SOURCE_READERF_STREAMTICK)
	{
		TRM::Output::console("Stream tick..");
	}

	if (flags & MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)
	{
		// The format changed. Reconfigure the decoder.
		TRM::Output::console("Format changed. Reconfiguring decoder.");
		if (!InitializeStream(preserved_stream_index))
		{
			TRM::Output::console("Decoder reconfiguration failed.");
			return false;
		}
	}

	while (p_lastsourcesample_frontbuffer!=nullptr)
	{
		std::this_thread::yield();
		if (!continue_sampling)
		{
			return false;
		}
	}

	lastsourcesamplemutex.lock();
	p_lastsourcesample_frontbuffer = p_lastsourcesample_backbuffer;
	//disposal of frontbuffer is taken care of by the downstream processor
	lastsourcesamplemutex.unlock();
	p_lastsourcesample_backbuffer = nullptr;
}

bool MF_Grabber::FindDeviceStreams()
{
	for (auto it = input_streams.begin(); it != input_streams.end(); it++)
	{
		it->Release();
	}
	input_streams.clear();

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
			TRM::Output::debug("Finished reading streams. Previous exception was due to attempt at reading too many streams");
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

			input_streams.push_back(s);
			++dwMediaTypeIndex;
			//pType->Release();
		}
		else
		{
			keepchecking = false;
			TRM::Output::console("Loop exited prematurely.");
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
	else if (subtype == MFVideoFormat_ARGB32)
	{
		return "ARGB32";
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
	else if (subtype == MFVideoFormat_MJPG)
	{
		return "MJPG";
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
	for (auto it = input_streams.begin(); it != input_streams.end(); it++)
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
				consolestr += TRM::Strings::tostring(number) + ". " + "Stream=" + TRM::Strings::tostring(it->index) + " ";
				number++;

				consolestr += it->StringRepresentation();

				TRM::Output::console(consolestr);
			}
		}
	}	
}

bool MF_Grabber::InitializeStream(int stream_index)
{
	HRESULT hr;

	this->preserved_stream_index = -1;

	bool retval = true;

	if (stream_index<0 || stream_index>input_streams.size() - 1)
	{
		TRM::Output::console("Stream index provided in invalid. An integer from 0 to " + TRM::Strings::tostring(stream_index > input_streams.size() - 1) + " was expected.");
		retval = false;
	}

	this->preserved_stream_index = stream_index;

	hr = pReader->SetCurrentMediaType(input_streams[stream_index].index, NULL, input_streams[stream_index].mediatype);

	//NV12 conversion
	IMFMediaType* pColorDSPNV12OutputType;
	hr = MFCreateMediaType(&pColorDSPNV12OutputType);
	input_streams[stream_index].mediatype->CopyAllItems(pColorDSPNV12OutputType);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPNV12OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_NV12DSP));
	hr = m_p_to_NV12DSP->SetInputType(0, input_streams[stream_index].mediatype, 0);
	hr = m_p_to_NV12DSP->SetOutputType(0, pColorDSPNV12OutputType, 0);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't create NV12 converter.");
	}
	if (pColorDSPNV12OutputType)
	{
		pColorDSPNV12OutputType->Release();
		pColorDSPNV12OutputType = nullptr;
	}

	//YV12 conversion
	IMFMediaType* pColorDSPYV12OutputType;
	hr = MFCreateMediaType(&pColorDSPYV12OutputType);
	input_streams[stream_index].mediatype->CopyAllItems(pColorDSPYV12OutputType);
	hr = pColorDSPYV12OutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPYV12OutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_YV12);
	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_YV12DSP));
	hr = m_p_to_YV12DSP->SetInputType(0, input_streams[stream_index].mediatype, 0);
	hr = m_p_to_YV12DSP->SetOutputType(0, pColorDSPYV12OutputType, 0);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't create YV12 converter.");
	}
	if (pColorDSPYV12OutputType)
	{
		pColorDSPYV12OutputType->Release();
		pColorDSPYV12OutputType = nullptr;
	}

	//uncompressed conversion
	IMFMediaType* pColorDSPuncompressedOutputType;
	hr = MFCreateMediaType(&pColorDSPuncompressedOutputType);
	input_streams[stream_index].mediatype->CopyAllItems(pColorDSPuncompressedOutputType);
	hr = pColorDSPuncompressedOutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	hr = pColorDSPuncompressedOutputType->SetGUID(MF_MT_SUBTYPE, Uncompressed_MF_Format);
	hr = CoCreateInstance(CLSID_CColorConvertDMO, NULL, CLSCTX_ALL, IID_PPV_ARGS(&m_p_to_uncompressedDSP));
	hr = m_p_to_uncompressedDSP->SetInputType(0, input_streams[stream_index].mediatype, 0);
	hr = m_p_to_uncompressedDSP->SetOutputType(0, pColorDSPuncompressedOutputType, 0);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't create uncompressed converter.");
	}
	if (pColorDSPuncompressedOutputType)
	{
		pColorDSPuncompressedOutputType->Release();
		pColorDSPuncompressedOutputType = nullptr;
	}

	//
	//H.264 Transform Initialization
	//
	InitializeH264Encoder();

	//MJPEG
	InitializeJPEGEncoder();

	return retval;
}

IMFSample* MF_Grabber::Convert_SourceSample_Colorspace(IMFSample * sample, IMFTransform* p_colorspace_transform, GUID output_format)
{
	//sw_colorspace_conversion_setup.start();

	MFT_OUTPUT_DATA_BUFFER poutputdata;
	IMFSample* pconvertedsample = nullptr;
	IMFMediaBuffer* pmedbufoutput = nullptr;

	HRESULT hr = MFCreateSample(&pconvertedsample);
	if (hr != S_OK)
	{
		TRM::Output::console("Error creating sample.");
		return nullptr;
	}

	hr = MFCreate2DMediaBuffer(GetImageWidth(), GetImageHeight(), output_format.Data1, false, &pmedbufoutput);
	if (hr != S_OK)
	{
		TRM::Output::console("Error creating 2D media buffer.");
		return nullptr;
	}

	hr = pconvertedsample->AddBuffer(pmedbufoutput);
	if (hr != S_OK)
	{
		TRM::Output::console("Error adding buffer.");
		return nullptr;
	}

	ZeroMemory(&poutputdata, sizeof(MFT_OUTPUT_DATA_BUFFER));
	poutputdata.dwStreamID = 0;
	poutputdata.dwStatus = 0;
	poutputdata.pEvents = NULL;
	poutputdata.pSample = pconvertedsample;

	DWORD dwDSPStatus = 0;
	//IMFSample* pIYUVSample = NULL;
	MFT_INPUT_STREAM_INFO info;
	hr = p_colorspace_transform->GetInputStreamInfo(0, &info);
	if (hr != S_OK)
	{
		TRM::Output::console("Error getting input stream info.");
		return nullptr;
	}

	//sw_colorspace_conversion_setup.stop();

	hr = p_colorspace_transform->ProcessInput(0, sample, 0); //Will provide only one sample, every next call will result in MF_E_NOTACCEPTING
	if (hr != S_OK)
	{
		TRM::Output::console("Error processing input.");
		return nullptr;
	}

	hr = p_colorspace_transform->ProcessOutput(0, 1, &poutputdata, &dwDSPStatus); // Always returns MF_E_TRANSFORM_NEED_MORE_INPUT
	if (hr != S_OK)
	{
		TRM::Output::console("Error processing output.");
		return nullptr;
	}

	
	if (pmedbufoutput)
	{
		pmedbufoutput->Release();
		pmedbufoutput = nullptr;
	}

	return poutputdata.pSample;
}

int MF_Grabber::Get_Max_Transform_Output_Sample_Size(IMFTransform* ptransform)
{
	MFT_OUTPUT_STREAM_INFO StreamInfo;

	HRESULT hr = ptransform->GetOutputStreamInfo(0, &StreamInfo);
	if (hr != S_OK)
	{
		TRM::Output::console("Error getting output stream info."); return -1;
	}
	return StreamInfo.cbSize;
}

IMFSample* MF_Grabber::Transform_NV12Sample(IMFTransform* ptransform, IMFSample * sample, int streamsize)
{
	MFT_OUTPUT_DATA_BUFFER p_data_out;
	IMFSample* p_sample_out;
	IMFMediaBuffer* p_buffer_out = nullptr;
	

	HRESULT hr = MFCreateSample(&p_sample_out);
	if (hr != S_OK)
	{
		TRM::Output::console("Error creating sample."); return nullptr;
	}

	hr = MFCreateMemoryBuffer(streamsize, &p_buffer_out);
	if (hr != S_OK)
	{
		TRM::Output::console("Error creating memory buffer."); return nullptr;
	}

	hr = p_sample_out->AddBuffer(p_buffer_out);
	if (hr != S_OK)
	{
		TRM::Output::console("Error adding buffer."); return nullptr;
	}

	p_data_out.dwStreamID = 0;
	p_data_out.dwStatus = 0;
	p_data_out.pEvents = NULL;
	p_data_out.pSample = p_sample_out;

	DWORD dwDSPStatus = 0;
	//IMFSample* pIYUVSample = NULL;
	MFT_INPUT_STREAM_INFO info;
	hr = ptransform->GetInputStreamInfo(0, &info);
	if (hr != S_OK)
	{
		TRM::Output::console("Error getting input stream info."); return nullptr;
	}

	hr = ptransform->ProcessInput(0, sample, 0);
	if (hr != S_OK)
	{
		TRM::Output::console("Error processing input."); return nullptr;
	}

	bool outputavailable = true;
	while (outputavailable)
	{
		hr = ptransform->ProcessOutput(0, 1, &p_data_out, &dwDSPStatus);
		if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT)
		{
			TRM::Output::console("Building H.264 buffer.");
			return nullptr;
		}
		else if (hr != S_OK)
		{
			TRM::Output::console("Error processing output.");
			return nullptr;
		}

		//Check to see if there's still output available
		DWORD dwFlags;
		hr = ptransform->GetOutputStatus(&dwFlags);
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't get output status.");
			return nullptr;
		}
		else
		{
			outputavailable = dwFlags & MFT_OUTPUT_STATUS_SAMPLE_READY;
		}
	}

	if (p_buffer_out)
	{
		p_buffer_out->Release();
		p_buffer_out = nullptr;
	}

	return p_data_out.pSample;	
}

bool MF_Grabber::CompressedSample_To_Array(IMFTransform * ptransform, IMFSample * pNV12sample)
{
	IMFSample* p_outputsample = nullptr;
	
	int streamsize = 0;
	streamsize = Get_Max_Transform_Output_Sample_Size(ptransform);
	p_outputsample = Transform_NV12Sample(ptransform, pNV12sample, streamsize);
	if (p_outputsample != nullptr) //Not elegant, but while initially buffering, the function returns nullptr
	{
		data_mutex.lock();
		//asynchronous_data_backbuffer.image_resized_flag(streamsize);
		if (!MF_Functions::sample_to_array_compressedgeneric(&asynchronous_data_backbuffer, p_outputsample, &current_backbuffer_size))
		{
			TRM::Output::console("Error converting sample to array.");
			return false;
		}
		data_mutex.unlock();
		//TRM::Output::console("Successfully output. Now...do something with it!");
	}

	if (p_outputsample)
	{
		p_outputsample->Release();
		p_outputsample = nullptr;
	}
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
		TRM::Output::console("Device creation failed.");
		return false;
	}

	TRM::Output::console("D3D feature level is " + m.at(dev->GetFeatureLevel()));

	if (dev->GetFeatureLevel() < D3D_FEATURE_LEVEL_10_1)
	{
		TRM::Output::console("Feature levels less than 10.1 are unlikely to allow hardware accelerated video processing.");
	}
	else
	{
		ID3D11VideoDevice* p_vd = nullptr;
		dev->QueryInterface<ID3D11VideoDevice>(&p_vd);
	}

	//hr = DXVA2CreateVideoService(dev, IID_PPV_ARGS(&p_DXvp));
	if (hr != S_OK)
	{
		TRM::Output::console("Video service creation failed.");
		return false;
	}

	return true;
}

unsigned int MF_Grabber::GetImageWidth()
{
	return input_streams[preserved_stream_index].output_dimensions[0];
}

unsigned int MF_Grabber::GetImageHeight()
{
	return input_streams[preserved_stream_index].output_dimensions[1];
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
	return input_streams[preserved_stream_index].output_max_framerate;
}

int MF_Grabber::Get_Frame_Size()
{
	int retval;
	switch (output_format)
	{
	case NV12:
		return ceil(1.5*GetResizedImagePixelCount());
	case H264:
		return Get_Max_Transform_Output_Sample_Size(p_H264transform);
	case MJPG:
		retval = tjBufSize(GetImageWidth(), GetImageHeight(), TJSAMP_420);
		return retval;
	default:
		return -1;
	}
}

void MF_Grabber::Pause_Acquisition()
{
	paused = true;
}

void MF_Grabber::Resume_Acquisition()
{
	paused = false;
}

bool MF_Grabber::ProcessSampleColorspaceConversion()
{
	while (p_colorspaceconvertedsample_frontbuffer != nullptr)
	{
		std::this_thread::yield();
		if (!continue_asynchronous_colorspaceconversion)
		{
			return false;
		}
	}

	IMFSample* p_inputsample;
	IMFSample* p_uncompressedout_sample;

	lastsourcesamplemutex.lock();
	p_inputsample = p_lastsourcesample_frontbuffer;
	p_lastsourcesample_frontbuffer = nullptr;
	lastsourcesamplemutex.unlock();

	//sw_pixelspaceconversion.start();
	if (p_inputsample)
	{
	//	this runs fine the first time but throws an error the second time through

		//First fill the RGB32 buffer for rendering this on the serving workstation
		if (input_streams[preserved_stream_index].media_subtype != Uncompressed_MF_Format)
		{
			p_uncompressedout_sample = Convert_SourceSample_Colorspace(p_inputsample, m_p_to_uncompressedDSP, Uncompressed_MF_Format);
		}
		else
		{
			p_uncompressedout_sample = p_inputsample;
		}
		MF_Functions::sample_to_array_uncompressedgeneric(&uncompressed_buffer, p_uncompressedout_sample, Uncompressed_MF_Format, GetResizedImageWidth(), GetResizedImageHeight());
		p_uncompressedout_sample->Release();
		p_uncompressedout_sample = nullptr;

		//Now convert to the necessary output format
		switch (output_format)
		{
		case NV12:
		case H264:
			if (input_streams[preserved_stream_index].media_subtype != MFVideoFormat_NV12)
			{
				p_colorspaceconvertedsample_backbuffer = Convert_SourceSample_Colorspace(p_inputsample, m_p_to_NV12DSP, MFVideoFormat_NV12);
				p_inputsample->Release();
				p_inputsample = nullptr;
			}
			else
			{
				p_colorspaceconvertedsample_backbuffer = p_inputsample;
				p_inputsample = nullptr; //Don't dispose since the sample is being reused
			}
			break;
		case MJPG:			
			//Pixel format conversion, libjpeg takes YV12 as input
			//sw_pixelformatconversion.start();
			if (input_streams[preserved_stream_index].media_subtype != MFVideoFormat_YV12)
			{
				p_colorspaceconvertedsample_backbuffer = Convert_SourceSample_Colorspace(p_inputsample, m_p_to_YV12DSP, MFVideoFormat_YV12);
				p_inputsample->Release();
				p_inputsample = nullptr;
			}
			else
			{
				p_colorspaceconvertedsample_backbuffer = p_inputsample;
				p_inputsample = nullptr; //Don't dispose since the sample is being reused
			}
			//sw_pixelformatconversion.stop();
			break;
		default:
			break;
		}

		colorspaceconvertedsamplemutex.lock();
		p_colorspaceconvertedsample_frontbuffer = p_colorspaceconvertedsample_backbuffer; //Disposal is taken care of by the downstream processor
		colorspaceconvertedsamplemutex.unlock();
	}

	//sw_pixelspaceconversion.stop();

	return true;
}

bool MF_Grabber::ProcessSampleEncoding()
{
	IMFSample* p_inputsample;
	colorspaceconvertedsamplemutex.lock();
	p_inputsample = p_colorspaceconvertedsample_frontbuffer;
	p_colorspaceconvertedsample_frontbuffer = nullptr;
	colorspaceconvertedsamplemutex.unlock();

	if (p_inputsample)
	{
		if (!discard_frames)
		{
			while (asynchronous_image_available)
			{
				std::this_thread::yield();
			if (!continue_asynchronous_encoding)
				{
					p_inputsample->Release();
					return false;
				}
			}
		}

		switch (output_format)
		{
		case NV12:
		{
			data_mutex.lock();
			bool array_filled = MF_Functions::sample_to_array_uncompressedgeneric(&asynchronous_data_backbuffer, p_inputsample, MFVideoFormat_NV12, GetResizedImageWidth(), GetResizedImageHeight()); //This works
			if (!array_filled)
			{
				TRM::Output::console("Contiguous buffer copy failed.");
				return false;
			}
			current_backbuffer_size = Get_Frame_Size();
			data_mutex.unlock();
			break;
		}
		case H264:
			CompressedSample_To_Array(p_H264transform, p_inputsample);

			break;
		case MJPG:
			//sw_colorspace_conversion.start();
			YV12_to_JPEG(p_inputsample); //Pretty much all the time in this block is spent here, and this can't be made more efficient.
			//sw_colorspace_conversion.stop();
			data_mutex.lock();
			if (asynchronous_data_backbuffer.size() < jpeg_buffer_size)
			{
				int maxsize = tjBufSize(GetImageWidth(), GetImageHeight(), TJSAMP_420);
				asynchronous_data_backbuffer.resize(maxsize);
				if (asynchronous_data_backbuffer.size() < jpeg_buffer_size)
				{
					asynchronous_data_backbuffer.resize(jpeg_buffer_size);
				}
			}
			current_backbuffer_size = jpeg_buffer_size;
			memcpy(asynchronous_data_backbuffer.data(), jpeg_buffer, jpeg_buffer_size);
			data_mutex.unlock();

		default:
			break;
		}

		asynchronous_image_available = true;

		p_inputsample->Release();
		p_inputsample = nullptr;
	}
	return true;
}

void MF_Grabber::SetScaleRatio(int ratio)
{
	resize_ratio = ratio;
}

std::wstring MF_Grabber::CompressionFormat(ImageStream_OutputFormat format_index)
{
	switch (format_index)
	{
	case NV12:
		return L"NV12 (uncompressed)";
	case H264:
		return L"H.264";
	case MJPG:
		return L"MJPG";
	}
}

void MF_Grabber::Start_Asynchronous_Acquisition(ImageStream_OutputFormat outputformat)
{
	continue_sampling = false;
	continue_asynchronous_encoding = false;
	continue_asynchronous_colorspaceconversion = false;

	asynchronous_image_available = false; //This function doesn't properly terminate all the threads. Will changing this value help?

	if (samplethread.joinable())
	{
		samplethread.join();
	}

	if (asynchronous_encoding_thread.joinable())
	{
		asynchronous_encoding_thread.join();
	}

	if (asynchronous_colorspaceconversion_thread.joinable())
	{
		asynchronous_colorspaceconversion_thread.join();
	}
	
	this->output_format = outputformat;

	switch (outputformat)
	{
	case NV12:
	case MJPG:
		discard_frames = true;
		break;
	case H264:
		discard_frames = false;
		break;
	default:
		discard_frames = false;
	}

	data_mutex.lock();
	asynchronous_data_frontbuffer.resize(Get_Frame_Size());
	asynchronous_data_backbuffer.resize(asynchronous_data_frontbuffer.size());
	data_mutex.unlock();

	continue_sampling = true;
	samplethread = std::thread(&MF_Grabber::SampleLoop, this);
	
	continue_asynchronous_colorspaceconversion = true;
	asynchronous_colorspaceconversion_thread = std::thread(&MF_Grabber::Asynchronous_ColorspaceConversion, this);

	continue_asynchronous_encoding = true;
	asynchronous_encoding_thread = std::thread(&MF_Grabber::Asynchronous_Encoding, this);
}

bool MF_Grabber::New_Asynchronous_Image_Available()
{
	return asynchronous_image_available;
}

std::vector<unsigned char>* MF_Grabber::GetCurrentImageUncompressedBackbufferData()
{
	return &uncompressed_buffer;
}

MF_Grabber::Image_For_Comm MF_Grabber::GetCurrentImageDataAndAcquireNext()
{
	//sw_getcurrentimagedata.start();
	Image_For_Comm retval;

	data_mutex.lock();
	asynchronous_data_frontbuffer=asynchronous_data_backbuffer;
	current_frontbuffer_size = current_backbuffer_size;
	data_mutex.unlock();

	asynchronous_image_available = false;

	retval.imagedata = &asynchronous_data_frontbuffer;
	retval.length = current_frontbuffer_size;

	//sw_getcurrentimagedata.stop();
	return retval;
}

void MF_Grabber::Asynchronous_ColorspaceConversion()
{
	while (continue_asynchronous_colorspaceconversion)
	{
		ProcessSampleColorspaceConversion();
	}
}

void MF_Grabber::Asynchronous_Encoding()
{
	while (continue_asynchronous_encoding)
	{
		ProcessSampleEncoding();
	}
}
