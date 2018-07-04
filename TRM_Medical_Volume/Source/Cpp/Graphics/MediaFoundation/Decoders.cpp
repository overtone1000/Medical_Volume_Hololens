#include "Decoders.h"

bool Decoders::CreateSoftwareVideoDecoderFromActivate(IMFActivate ** decoders, UINT32 decoder_count, IMFTransform ** p_videodecoder)
{
	bool retval = false;

	//Create H.264 Encoder MFT instance
	if (*p_videodecoder)
	{
		(*p_videodecoder)->Release();
		(*p_videodecoder) = nullptr;
	}

	for (UINT32 n = 0; n < decoder_count; n++)
	{
		//MFT_REGISTER_TYPE_INFO
		UINT8* outputtypes;
		UINT32 outputtypes_count;
		decoders[n]->GetAllocatedBlob(MFT_OUTPUT_TYPES_Attributes, &outputtypes, &outputtypes_count);
		MFT_REGISTER_TYPE_INFO* castoutputtypes = (MFT_REGISTER_TYPE_INFO*)(outputtypes);

		for (int m = 0; m < outputtypes_count / sizeof(MFT_REGISTER_TYPE_INFO); m++)
		{
			//TRM::Output::console(TRM::Strings::tostring(n) + "." + TRM::Strings::tostring(m) + ":" + VideoSubtype_to_String(castinputtypes[m].guidSubtype));
			if (castoutputtypes[m].guidSubtype == MFVideoFormat_NV12)
			{
				//TRM::Output::console("H.264 encoder matching selected input type of " + VideoSubtype_to_String(castinputtypes[m].guidSubtype) + " detected. Selecting encoder.");
				HRESULT hr = decoders[n]->ActivateObject(IID_PPV_ARGS(p_videodecoder));
				if (hr != S_OK)
				{
					TRM::Output::console("Decoder creation failed.");
				}
				else
				{
					TRM::Output::console("Decoder creation successful.");
					retval = true;
					n = decoder_count;
					break;
				}
			}
		}

		CoTaskMemFree(outputtypes);
	}

	return retval;
}

Decoders::NV12_Resources::NV12_Resources()
{
}

Decoders::NV12_Resources::~NV12_Resources()
{
	if (tex_NV12)
	{
		tex_NV12->Release();
		tex_NV12 = nullptr;
	}
	if (srv_NV12_luma)
	{
		srv_NV12_luma->Release();
		srv_NV12_luma = nullptr;
	}
	if (srv_NV12_chroma)
	{
		srv_NV12_chroma->Release();
		srv_NV12_chroma = nullptr;
	}
}

void Decoders::NV12_Resources::UpdateSize(unsigned int image_width, unsigned int image_height)
{
	image_data_buffer_mutex_NV12.lock();
	TRM::Output::debug("Updating NV12 size.");
	this->image_width = image_width;
	this->image_height = image_height;
	int nv12bytes = ceil(image_width*image_height*1.5); //12 bits per pixel for NV12

	imagedata_NV12.clear();
	imagedata_NV12.resize(nv12bytes);
	for (int n = 0; n < nv12bytes; n++)
	{
		imagedata_NV12[n] = (unsigned char)(((float)rand() / (float)RAND_MAX) * 255);
	}
	image_data_buffer_mutex_NV12.unlock();
}

void Decoders::NV12_Resources::CreateTextures(ID3D11Device* device)
{
	pDesc_NV12.Width = image_width;
	pDesc_NV12.Height = image_height;
	pDesc_NV12.MipLevels = 1;
	pDesc_NV12.Format = DXGI_FORMAT::DXGI_FORMAT_NV12;
	pDesc_NV12.Usage = D3D11_USAGE_DYNAMIC;
	pDesc_NV12.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc_NV12.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	pDesc_NV12.MiscFlags = 0; //was 0 in old program
	pDesc_NV12.ArraySize = 1;
	pDesc_NV12.SampleDesc.Count = 1;
	pDesc_NV12.SampleDesc.Quality = 0;

	srvDesc_NV12_luma.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc_NV12_luma.Texture3D.MostDetailedMip = 0;
	srvDesc_NV12_luma.Texture3D.MipLevels = -1;
	srvDesc_NV12_luma.Format = DXGI_FORMAT_R8_UNORM;

	srvDesc_NV12_chroma = srvDesc_NV12_luma;
	srvDesc_NV12_chroma.Format = DXGI_FORMAT_R8G8_UNORM;

	if (tex_NV12)
	{
		tex_NV12->Release();
		tex_NV12 = nullptr;
	}
	HRESULT res = device->CreateTexture2D(&pDesc_NV12, nullptr, &tex_NV12);
	if (res != S_OK)
	{
		TRM::Output::debug("Error: Problem with texture 2D creation");
	}



	if (srv_NV12_luma)
	{
		srv_NV12_luma->Release();
		srv_NV12_luma = nullptr;
	}

	if (srv_NV12_chroma)
	{
		srv_NV12_chroma->Release();
		srv_NV12_chroma = nullptr;
	}

	if (tex_NV12 != nullptr)
	{
		HRESULT res = device->CreateShaderResourceView(tex_NV12, &srvDesc_NV12_luma, &srv_NV12_luma);
		if (res != S_OK)
		{
			TRM::Output::debug("Error: Problem with texture 2D resource view creation");
		}

		res = device->CreateShaderResourceView(tex_NV12, &srvDesc_NV12_chroma, &srv_NV12_chroma);
		if (res != S_OK)
		{
			TRM::Output::debug("Error: Problem with texture 2D resource view creation");
		}
	}

	TRM::Output::debug("Created NV12 resources.");
}

void Decoders::NV12_Resources::UpdateTextures(ID3D11DeviceContext * context)
{
	D3D11_MAPPED_SUBRESOURCE mapped;
	mapped.RowPitch = image_width;
	mapped.DepthPitch = image_height*image_width;

	image_data_buffer_mutex_NV12.lock();
	//TRM::Output::debug("Updating textures.");
	context->Map(tex_NV12, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	memcpy(mapped.pData, imagedata_NV12.data(), imagedata_NV12.size());

	context->Unmap(tex_NV12, 0);
	image_data_buffer_mutex_NV12.unlock();
	//texture_parameters_mutex.unlock();
	//TRM::Output::debug("Texture updated.");
	
}

void Decoders::NV12_Resources::UpdateData(const char* data, int data_length)
{
	image_data_buffer_mutex_NV12.lock();
	//TRM::Output::debug("Updating data directly.");
	imagedata_NV12.assign((const byte*)data, (const byte*)(data + data_length));
	image_data_buffer_mutex_NV12.unlock();
}

Decoders::Decoder_MJPEG_to_NV12::Decoder_MJPEG_to_NV12()
{
}

Decoders::Decoder_MJPEG_to_NV12::~Decoder_MJPEG_to_NV12()
{
}

bool Decoders::Decoder_MJPEG_to_NV12::Initialize()
{
	UINT32 results_count;
	IMFActivate** results;
	MFT_REGISTER_TYPE_INFO input_decoderInfo;
	input_decoderInfo.guidMajorType = MFMediaType_Video;
	input_decoderInfo.guidSubtype = MFVideoFormat_MJPG;
	MFT_REGISTER_TYPE_INFO output_decoderInfo;
	output_decoderInfo.guidMajorType = MFMediaType_Video;
	output_decoderInfo.guidSubtype = MFVideoFormat_NV12;

	bool decoder_created = false;

	HRESULT hr = MFTEnumEx(MFT_CATEGORY_VIDEO_DECODER, MFT_ENUM_FLAG_ALL, &input_decoderInfo, &output_decoderInfo, &results, &results_count);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't enumerate video decoders.");
		return false;
	}
	if (results_count <= 0) {
		TRM::Output::console("No MJPG decoder found.");
		return false;
	}
	else
	{
		TRM::Output::console(TRM::Strings::tostring(results_count) + " decoders found.");
		decoder_created = Decoders::CreateSoftwareVideoDecoderFromActivate(results, results_count, &p_MF_MJPEGdecoder);
	}
	for (UINT32 n = 0; n < results_count; n++)
	{
		results[n]->ShutdownObject();
		results[n]->Release();
		results[n] = nullptr;
	}
	CoTaskMemFree(results);

	return true;
}

bool Decoders::Decoder_MJPEG_to_NV12::Update(unsigned int image_width, unsigned int image_height)
{
	if (!p_MF_MJPEGdecoder)
	{
		TRM::Output::debug("No valid MJPEG decoder.");
		return false;
	}

	DWORD flags = 0;

	IMFMediaType* inputtype;
	HRESULT hr = MFCreateMediaType(&inputtype);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't create media type.");
	}
	inputtype->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	inputtype->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_MJPG);

	hr = MFSetAttributeSize(inputtype, MF_MT_FRAME_SIZE, image_width, image_height);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't set frame size.");
	}

	hr = p_MF_MJPEGdecoder->SetInputType(0, inputtype, flags);
	if (hr == MF_E_INVALIDTYPE)
	{
		TRM::Output::debug("Invalid input type.");
	}
	else if (hr == MF_E_TRANSFORM_TYPE_NOT_SET)
	{
		TRM::Output::debug("Need to set output type first");
	}
	else if (hr == MF_E_INVALIDSTREAMNUMBER)
	{
		TRM::Output::debug("Invalid stream number.");
	}
	else if (hr == MF_E_INVALIDMEDIATYPE)
	{
		TRM::Output::debug("Invalid media type.");
	}
	else if (hr == MF_E_UNSUPPORTED_D3D_TYPE)
	{
		TRM::Output::debug("Unsupported D3D type");
	}
	else if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't set input type.");
	}

	IMFMediaType* outputtype;
	hr = MFCreateMediaType(&outputtype);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't create media type.");
	}
	outputtype->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	outputtype->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
	hr = p_MF_MJPEGdecoder->GetOutputAvailableType(0, 0, &outputtype);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't get output available type.");
	}
	hr = p_MF_MJPEGdecoder->SetOutputType(0, outputtype, flags);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't set output type.");
	}
}

bool Decoders::Decoder_MJPEG_to_NV12::Tranform(NV12_Resources* nv12, unsigned char * mjpeg_data, int data_length)
{
	HRESULT hr;

	IMFSample * pMJPGsample = nullptr;

	IMFMediaBuffer* pmedbufMJPG = nullptr;

	bool continue_function = true;

	bool success = false;

	if (continue_function)
	{
		hr = MFCreateSample(&pMJPGsample);
		if (hr != S_OK)
		{
			TRM::Output::console("Error creating sample.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		hr = MFCreateMemoryBuffer(data_length, &pmedbufMJPG);
		if (hr != S_OK)
		{
			TRM::Output::console("Error creating memory buffer.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		hr = pMJPGsample->RemoveAllBuffers();
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't remove buffers.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		BYTE* p_dest;
		DWORD maxsize = 0;
		DWORD length = 0;
		hr = pmedbufMJPG->Lock(&p_dest, &maxsize, &length);
		if (hr != S_OK)
		{
			TRM::Output::console("Error locking buffer.");
			continue_function = false;
		}

		memcpy(p_dest, mjpeg_data, data_length);

		hr = pmedbufMJPG->Unlock();
		if (hr != S_OK)
		{
			TRM::Output::console("Error unlocking buffer.");
			continue_function = false;
		}

		hr = pmedbufMJPG->SetCurrentLength(data_length);
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't set buffer length.");
			continue_function = false;
		}

		hr = pMJPGsample->AddBuffer(pmedbufMJPG);
		if (hr != S_OK)
		{
			TRM::Output::console("Error adding buffer.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		hr = p_MF_MJPEGdecoder->ProcessInput(0, pMJPGsample, 0);
		if (hr != S_OK)
		{
			TRM::Output::console("Error processing input.");
			//continue_function = false;
		}
	}

	if (continue_function)
	{
		success = Process(nv12);
	}

	if (pMJPGsample)
	{
		pMJPGsample->Release();
		pMJPGsample = nullptr;
	}

	if (pmedbufMJPG)
	{
		pmedbufMJPG->Release();
		pmedbufMJPG = nullptr;
	}


	return success;
}

bool Decoders::Decoder_MJPEG_to_NV12::Process(NV12_Resources* nv12)
{
	bool continue_function = true;
	bool success = false;
	HRESULT hr;

	IMFSample * pNV12sample = nullptr;
	IMFMediaType* poutputtype = nullptr;
	IMFMediaBuffer* pbackbuffer = nullptr;

	DWORD outputstatus;
	hr = p_MF_MJPEGdecoder->GetOutputStatus(&outputstatus);
	if (hr != S_OK)
	{
		if (hr == MF_E_NOTACCEPTING)
		{
			TRM::Output::console("MF_E_NOTACCEPTING");
		}
		else if (hr == E_NOTIMPL)
		{
			TRM::Output::console("GetOutputStatus not implemented. Call to ProcessOutput will determine whether ouptut is available.");
		}
		else if (hr == MF_E_TRANSFORM_TYPE_NOT_SET)
		{
			TRM::Output::console("Transform type not set.");
			continue_function = false;
		}
		else
		{
			TRM::Output::console("Couldn't get output status.");
		}
	}
	else if (outputstatus != MFT_OUTPUT_STATUS_SAMPLE_READY)
	{
		TRM::Output::console("Output isn't available.");
		//continue_function = false; //one sample described that this flag never gets set.
	}

	MFT_OUTPUT_STREAM_INFO osi;
	hr = p_MF_MJPEGdecoder->GetOutputStreamInfo(0, &osi);

	if (continue_function)
	{
		if (osi.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES | MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES))
		{
			//Transform should be able to allocate samples on its own
		}
		else
		{
			hr = MFCreateSample(&pNV12sample);
			if (hr != S_OK)
			{
				TRM::Output::console("Error creating sample.");
				continue_function = false;
			}

			hr = p_MF_MJPEGdecoder->GetOutputCurrentType(0, &poutputtype);
			if (hr != S_OK)
			{
				TRM::Output::console("Error getting urrent output type");
				continue_function = false;
			}

			hr = MFCreateMediaBufferFromMediaType(poutputtype, 0, 0, 0, &pbackbuffer);
			if (hr != S_OK)
			{
				TRM::Output::console("Error creating media backbuffer.");
				continue_function = false;
			}

			hr = pNV12sample->RemoveAllBuffers();
			if (hr != S_OK)
			{
				TRM::Output::console("Error removing buffers.");
				continue_function = false;
			}

			hr = pNV12sample->AddBuffer(pbackbuffer);
			if (hr != S_OK)
			{
				TRM::Output::console("Error adding backbuffer");
				continue_function = false;
			}
		}
	}

	MFT_OUTPUT_DATA_BUFFER pNV12data;
	pNV12data.dwStreamID = 0;
	pNV12data.dwStatus = 0;
	pNV12data.pEvents = NULL;
	pNV12data.pSample = pNV12sample;
	DWORD dwDSPStatus = 0;

	if (continue_function)
	{
		bool keep_processing = true;
		bool valid_image_acquired = false;
		while (keep_processing && continue_function)
		{
			hr = p_MF_MJPEGdecoder->ProcessOutput(0, 1, &pNV12data, &dwDSPStatus);
			if (hr == E_FAIL)
			{
				TRM::Output::debug("Not sure why process output is failing here.");
				continue_function = false;
			}
			else if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT)
			{
				continue_function = false;
				keep_processing = false;
			}
			else if (hr == MF_E_TRANSFORM_STREAM_CHANGE)
			{
				TRM::Output::console("Stream renegotiation required. This shouldn't have happened.");
				//continue_function = false;
			}
			else if (hr != S_OK)
			{
				TRM::Output::console("Error processing output.");
				continue_function = false;
			}
			else if (hr == S_OK)
			{
				valid_image_acquired = true;
			}

			if (dwDSPStatus & MFT_PROCESS_OUTPUT_STATUS_NEW_STREAMS)
			{
				//continue_function = HandleH264StreamChange();
				TRM::Output::console("Stream renegotiation required. This shouldn't have happened.");
			}
		}

		if (valid_image_acquired)
		{
			nv12->image_data_buffer_mutex_NV12.lock();
			//TRM::Output::debug("Updating data via sample to uncompressed function.");
			success = MF_Functions::sample_to_array_uncompressedgeneric(&(nv12->imagedata_NV12), pNV12data.pSample, MFVideoFormat_NV12, nv12->image_width, nv12->image_height);
			nv12->image_data_buffer_mutex_NV12.unlock();

			if (!success)
			{
				TRM::Output::console("Error converting sample to array.");
				continue_function = false;
			}
		}
	}


	if (pNV12sample)
	{
		pNV12sample->Release();
		pNV12sample = nullptr;
	}
	if (poutputtype)
	{
		poutputtype->Release();
		poutputtype = nullptr;
	}
	if (pbackbuffer)
	{
		pbackbuffer->Release();
		pbackbuffer = nullptr;
	}

	return success;
}

