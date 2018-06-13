#include "pch.h"
#include "ImageStream.h"

PerspectiveTransform ImageStream::default_orientation_view(XMFLOAT3(0, 0, 0), XMFLOAT3(0, 0, -1), XMFLOAT3(0, 1, 0));

ImageStream::ImageStream() :
	mesh_image(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK),
	mesh_frame(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_NONE)
	//mesh_frame_selected(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_NONE)
{
}

ImageStream::~ImageStream()
{
	ReleaseResources();
}

void ImageStream::InitializeAsynchronously(ID3D11Device * device, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator ^ locator, ViewProjection* view_projection)
{
	if (initialization_thread.joinable())
	{
		initialization_thread.join();
	}
	
	initialization_thread = std::thread(&ImageStream::Initialize,this,device, devicesupportsVPRT,locator, view_projection); //This is how a non-static member function of an instance must be called
}

void ImageStream::Initialize(ID3D11Device * device, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection)
{
	resources_initialized = false;
	context_initialized = false;

	ReleaseResources();

	this->view_projection = view_projection;
	
	TRM::Output::debug("Initializing Image Stream");

	sampler = CreateSamplerState(device);

	TRM::Output::debug("Initializing shaders");
	InitializeShaders(device, devicesupportsVPRT);
	
	//Create the blend state for depth buffering
	D3D11_BLEND_DESC BlendState;
	ZeroMemory(&BlendState, sizeof(D3D11_BLEND_DESC));
	for (int n = 0; n < 8; n++)
	{
		BlendState.RenderTarget[n].BlendEnable = TRUE;
		BlendState.RenderTarget[n].BlendOp = D3D11_BLEND_OP_ADD;
		BlendState.RenderTarget[n].BlendOpAlpha = D3D11_BLEND_OP_MAX;
		BlendState.RenderTarget[n].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		BlendState.RenderTarget[n].SrcBlend = D3D11_BLEND_SRC_ALPHA;
		BlendState.RenderTarget[n].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		BlendState.RenderTarget[n].SrcBlendAlpha = D3D11_BLEND_ONE;
		BlendState.RenderTarget[n].DestBlendAlpha = D3D11_BLEND_ONE;
	}
	DX::ThrowIfFailed(device->CreateBlendState(&BlendState, &g_pBlendState));
	/*
	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.position = XMFLOAT3(0, 0, 2);
	initialstate.transform.inherent_model_rotation.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.inherent_model_rotation.up = XMFLOAT3(0, 1, 0);
	initialstate.transform.camera.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.camera.up = XMFLOAT3(0, 1, 0);
	*/
	TRM::Output::debug("Creating dummy image.");
	image_width = 50;
	image_height = 50;
	SetTextureParameters(device, 0.5f);
	
	CreateNV12ImageDataBuffer();
	Create_h264toNV12_SoftwareVideoDecoder();
	Create_MJPEGtoNV12_SoftwareVideoDecoder();

	//CreateHardwareVideoDecoder(device);

	CreateVideoProcessor(device);
	ConfigureVideoProcessorTextures(device);
		
	TCP::StartTCPServer(ImageStream_TCPConstants::TCP_Port);
	UDP::StartUDPListener(ImageStream_TCPConstants::UDP_Port);
	//Don't do this. Causes a noticeable artifact.
	//TCP::Register_Command_Buffer(ImageStream_TCPConstants::Commands::update_image_data, (const char**)(&imagedata));

	menu.InitializeImageStreamMenu(device, devicesupportsVPRT, view_projection, &model, this);

	TRM::Output::debug("Image Stream initialization complete.");

	resources_initialized = true;
}

void ImageStream::Render(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	if (!rendering_enabled)
	{
		return;
	}

	// Loading is asynchronous. Resources must be created before drawing can occur.
	if (!resources_initialized)
	{
		return;
		TRM::Output::debug("ImageStream initialization isn't complete.");
	}

	//TRM::Output::debug("Starting image stream rendering.");

	if (!UpdateBuffers(deviceContext, cameraPose))
	{
		TRM::Output::debug("Buffers updated.");
		return;
	}

	float bf[4] = { 0, 0, 0, 0 };
	UINT sampleMask = 0xffffffff;
	deviceContext->OMSetBlendState(g_pBlendState, bf, sampleMask);
	if (!context_initialized)
	{
		context_initialized = true;
		TRM::Output::debug("Context initialized.");
	}

	if (!video_processor_context_initialized)
	{
		if (!set_texture_parameters_flag)//Don't do this if we're waiting for texture parameters to be set.
		{
			ConfigureVideoProcessorContext(deviceContext);
			ConfigureVideoProcessorSRVs(deviceContext);
			video_processor_context_initialized = true;
			//perform_blit = true; //Blit at least once, even with dummy data.
		}
	}
	else if (perform_blit) //Only perform blit if video processor context is initialized.
	{
		TRM::Output::debug("Performing blit.");

		HRESULT hr = S_FALSE;
		//This succeeds (although never resulted in a functional image) on the HoloLens but not the emulator
		//hr = p_videocontext->VideoProcessorBlt(p_NV12toRGB32processor, p_vpov, output_frame, video_stream_count, &vpstream);
		if (hr != S_OK)
		{
			TRM::Output::debug("Problem with blit.");
		}
		else
		{
			TRM::Output::debug("Blit reports success.");
		}
		perform_blit = false;
	}
	

	//TRM::Output::debug("Setting context.");
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, view_projection->Viewport());

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, model.ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());

	deviceContext->PSSetConstantBuffers(0, 1, model.ModelWorldTransformBuffer());
	deviceContext->PSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());
	
	//deviceContext->PSSetShaderResources(0, 1, &srv);
	deviceContext->PSSetSamplers(0, 1, &sampler);

	//TRM::Output::debug("Rendering lines.");
	cline_shader_hl.PushToContext(deviceContext);
	mesh_frame.Render(deviceContext, 2);

	cline_shader_hl_notransform.PushToContext(deviceContext);
	//model.debug_renderer.Render(deviceContext, 2);

	//TRM::Output::debug("Rendering texture.");
	//t_shader.PushToContext(deviceContext);
	//mesh_image.Render(deviceContext, 2);
	
	deviceContext->PSSetShaderResources(0, 1, &srv_NV12_luma);
	deviceContext->PSSetShaderResources(1, 1, &srv_NV12_chroma);
	//TRM::Output::debug("Rendering NV12 texture.");
	tNV12_shader_hl.PushToContext(deviceContext);
	mesh_image.Render(deviceContext, 2);
	
	//TRM::Output::debug("Finished ImageStream rednering.");

	menu.Render(deviceContext);
}

void ImageStream::Update(ID3D11Device * device, PerspectiveTransform* head_perspective, long long currenttime)
{
	if (!RenderingEnabled())
	{
		return;
	}

	if (!resources_initialized)
	{
		return;
	}

	//model.debug_renderer.Clear();

	if (set_texture_parameters_flag)
	{
		SetTextureParameters(device, 0.5f);
		set_texture_parameters_flag = false;
		video_processor_context_initialized = false;
	}

	if (face_me_flag)
	{
		PerspectiveTransform pseudo_head(head_perspective->GetOrigin(), model.HeadToObject(), TRM::DXMathHelper::xmfloat3_component_multiply(TRM::DXMathHelper::Constants::RightHandedCoordinateSystem::up,-1.0f));
		SetOrientation(&pseudo_head, currenttime);
		face_me_flag = false;
	}

	//
	model.Update(head_perspective, currenttime);
	menu.Update(currenttime, head_perspective);
	

	//This successfully positions the cursor 2 meters in front of the user when using the shader that ignores model-to-world space transform.
	//XMFLOAT3 cursorpos = TRM::DXMathHelper::xmfloat3_component_add(camera_position, camera_direction);
	
	//This successfully positions the cursor 2 meters in front of the model when using the shader the performs model-to-world transform
	//XMFLOAT3 cursorpos = XMFLOAT3(0, 0, 2);

	/*
	debug_renderer.AddCursor(cursorpos, 0.05, XMFLOAT4(1, 0, 0, 1));
	XMFLOAT3 testcursorpos = TRM::DXMathHelper::xmfloat3_component_add(camera_position, XMFLOAT3(0,0,1));
	debug_renderer.AddCursor(testcursorpos, 0.05, XMFLOAT4(0, 1, 0, 1));
	std::vector<XMFLOAT3> curve;
	curve.push_back(cursorpos);
	curve.push_back(testcursorpos);
	debug_renderer.AddCurve(curve, XMFLOAT4(0, 0, 1, 1));
	*/
	

	//Testing whether input texture is populated
	/*
	if (p_inputtex != nullptr)
	{
		D3D11_SHADER_RESOURCE_VIEW_DESC altsrvDesc;
		altsrvDesc.Format = DXGI_FORMAT_R8G8_UNORM;
		altsrvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		altsrvDesc.Texture2D.MostDetailedMip = 0;
		altsrvDesc.Texture2D.MipLevels = 1;
		//TRM::Output::debug("Creating alternate Texture2D resource view, really necessary?");
		res = device->CreateShaderResourceView(p_inputtex, &altsrvDesc, &altsrv);
		if (res != S_OK)
		{
			TRM::Output::debug("Error: Problem with texture 2D resource view creation");
		}
	}
	*/

	//model.debug_renderer.FinalizeMesh(device);

	
}

void ImageStream::CreateVideoProcessor(ID3D11Device* device)
{		

	TRM::Output::debug("Creating video processor.");

	HRESULT hr;
	hr = device->QueryInterface<ID3D11VideoDevice>(&p_videodevice);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create video device. Cannot create video processor context.");
		return;
	}

	if (p_vpe)
	{
		p_vpe->Release();
		p_vpe = nullptr;
	}

	if (p_NV12toRGB32processor)
	{
		p_NV12toRGB32processor->Release();
		p_NV12toRGB32processor = nullptr;
	}

	D3D11_VIDEO_PROCESSOR_CONTENT_DESC vpcd;
	vpcd.InputWidth = image_width;
	vpcd.InputHeight = image_height;
	vpcd.OutputWidth = vpcd.InputWidth;
	vpcd.OutputHeight = vpcd.InputHeight;
	vpcd.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT::D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
	vpcd.Usage = D3D11_VIDEO_USAGE::D3D11_VIDEO_USAGE_PLAYBACK_NORMAL;
	vpcd.InputFrameRate.Numerator = 10;
	vpcd.InputFrameRate.Denominator = 1;
	vpcd.OutputFrameRate.Numerator = 10;
	vpcd.OutputFrameRate.Denominator = 1;
	
	hr = p_videodevice->CreateVideoProcessorEnumerator(&vpcd, (ID3D11VideoProcessorEnumerator**)&p_vpe);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create video processor enumerator.");
	}

	

	UINT pflags;
	p_vpe->CheckVideoProcessorFormat(DXGI_FORMAT::DXGI_FORMAT_NV12, &pflags);
	TRM::Output::debug("Checking DXGI_FORMAT_NV12 support.");
	if (pflags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_INPUT)
	{
		TRM::Output::debug("Input supported.");
	}
	else
	{
		TRM::Output::debug("Input not supported.");
	}
	if (pflags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_OUTPUT)
	{
		TRM::Output::debug("Output supported.");
	}
	else
	{
		TRM::Output::debug("Output not supported.");
	}
	p_vpe->CheckVideoProcessorFormat(DXGI_FORMAT::DXGI_FORMAT_B8G8R8X8_UNORM, &pflags);
	TRM::Output::debug("Checking DXGI_FORMAT_B8G8R8X8_UNORM support.");
	if (pflags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_INPUT)
	{
		TRM::Output::debug("Input supported.");
	}
	else
	{
		TRM::Output::debug("Input not supported.");
	}
	if (pflags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_OUTPUT)
	{
		TRM::Output::debug("Output supported.");
	}
	else
	{
		TRM::Output::debug("Output not supported.");
	}

	FindBOBProcessorIndex(&video_processor_index);

	hr = p_videodevice->CreateVideoProcessor(p_vpe, video_processor_index, &p_NV12toRGB32processor);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create video processor.");
	}

	TRM::Output::debug("Finished creating video processor.");
}

void ImageStream::ConfigureVideoProcessorContext(ID3D11DeviceContext * devcon)
{
	TRM::Output::debug("Configuring video processor.");

	HRESULT hr = devcon->QueryInterface<ID3D11VideoContext>(&p_videocontext);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create video context.");
	}

	ID3D10Multithread* mt;
	hr = devcon->QueryInterface<ID3D10Multithread>(&mt);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create multithread context.");
	}
	else
	{
		if (mt->SetMultithreadProtected(true))
		{
			TRM::Output::debug("Could not set multithread context.");
		}
	}
	
	p_videocontext->VideoProcessorSetOutputStereoMode(p_NV12toRGB32processor,
		false);


	p_videocontext->VideoProcessorSetStreamStereoFormat(p_NV12toRGB32processor,
		0, false, D3D11_VIDEO_PROCESSOR_STEREO_FORMAT_SEPARATE, TRUE, TRUE, D3D11_VIDEO_PROCESSOR_STEREO_FLIP_NONE, 0);

	D3D11_VIDEO_COLOR bgcol;
	bgcol.RGBA.A = 1.0;
	bgcol.RGBA.R = 0.0;
	bgcol.RGBA.G = 1.0;
	bgcol.RGBA.B = 0.0;


	p_videocontext->VideoProcessorSetOutputBackgroundColor(p_NV12toRGB32processor, false, &bgcol);

	RECT targetrect;
	targetrect.left = 0;
	targetrect.top = 0;
	targetrect.right = image_width;
	targetrect.bottom = image_height;
	p_videocontext->VideoProcessorSetOutputTargetRect(p_NV12toRGB32processor, true, &targetrect);

	//This just fine tunes the color spaces.
	D3D11_VIDEO_PROCESSOR_COLOR_SPACE cs;
	cs.YCbCr_xvYCC = 1;
	p_videocontext->VideoProcessorSetOutputColorSpace(p_NV12toRGB32processor, &cs);
	p_videocontext->VideoProcessorSetStreamColorSpace(p_NV12toRGB32processor, video_stream_index, &cs); //Again with the stream index...

	p_videocontext->VideoProcessorSetStreamOutputRate(p_NV12toRGB32processor, video_stream_index, D3D11_VIDEO_PROCESSOR_OUTPUT_RATE_NORMAL, TRUE, NULL);

	p_videocontext->VideoProcessorSetStreamSourceRect(p_NV12toRGB32processor, video_stream_index, true, &targetrect); //Again with the stream index...

	p_videocontext->VideoProcessorSetStreamDestRect(p_NV12toRGB32processor, video_stream_index, true, &targetrect); //Again with the stream index...

	p_videocontext->VideoProcessorSetStreamFrameFormat(p_NV12toRGB32processor, video_stream_index, D3D11_VIDEO_FRAME_FORMAT::D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE);

	TRM::Output::debug("Finished configuring video processor.");
}

void ImageStream::ConfigureVideoProcessorTextures(ID3D11Device * device)
{
	TRM::Output::debug("Updating video processor textures.");

	if (p_inputtex)
	{
		p_inputtex->Release();
		p_inputtex = nullptr;
	}

	if (p_outputtex)
	{
		p_outputtex->Release();
		p_outputtex = nullptr;
	}

	D3D11_TEXTURE2D_DESC texdesc;
	texdesc.Width = image_width;
	texdesc.Height = image_height;
	texdesc.MipLevels = 1;
	texdesc.Format = DXGI_FORMAT::DXGI_FORMAT_NV12;
	texdesc.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	texdesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
	texdesc.CPUAccessFlags = 0;
	texdesc.MiscFlags = 0;
	texdesc.ArraySize = 1;
	texdesc.SampleDesc.Count = 1;
	texdesc.SampleDesc.Quality = 0;

	D3D11_SUBRESOURCE_DATA pInitialData;
	pInitialData.SysMemPitch = image_width;
	pInitialData.SysMemSlicePitch = imagedata_NV12.size();
	pInitialData.pSysMem = imagedata_NV12.data();

	HRESULT res = device->CreateTexture2D(&texdesc, &pInitialData, &p_inputtex);
	if (res != S_OK)
	{
		TRM::Output::debug("Could not create video processor input texture.");
	}

	/*
	D3D11_MAPPED_SUBRESOURCE mapped;
	deviceContext->Map(p_inputtex, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);

	mapped.RowPitch = pDesc.Width; //I think the bytes in each row is equal to the width in bytes
	mapped.DepthPitch = imagedata_NV12.size(); //...but there are 50% more rows, so 50% more bytes....
	memcpy(mapped.pData, imagedata_NV12.data(), imagedata_NV12.size());

	deviceContext->Unmap(p_inputtex, 0);
	*/

	texdesc.Format = DXGI_FORMAT::DXGI_FORMAT_B8G8R8A8_UNORM;
	res = device->CreateTexture2D(&texdesc, nullptr, &p_outputtex);
	if (res != S_OK)
	{
		TRM::Output::debug("Could not create video processor input texture.");
	}
}

void ImageStream::ConfigureVideoProcessorSRVs(ID3D11DeviceContext * devcon)
{
	if (p_videodevice == nullptr)
	{
		return;
	}
	if (p_vpiv)
	{
		p_vpiv->Release();
		p_vpiv = nullptr;
	}

	if (p_vpov)
	{
		p_vpov->Release();
		p_vpov = nullptr;
	}

	D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC vpivdesc;
	D3D11_TEX2D_VPIV vpivtex2d;
	vpivtex2d.MipSlice = 0;
	vpivtex2d.ArraySlice = 0;
	vpivdesc.ViewDimension = D3D11_VPIV_DIMENSION::D3D11_VPIV_DIMENSION_TEXTURE2D;
	vpivdesc.Texture2D = vpivtex2d;
	vpivdesc.FourCC = 0; //Using zero should automatically use the texture's format.
	HRESULT hr = p_videodevice->CreateVideoProcessorInputView(p_inputtex, p_vpe, &vpivdesc, &p_vpiv);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create Video Processor Input View");
	}

	D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC vpovdesc;
	D3D11_TEX2D_VPOV vpovtex2d;
	vpovtex2d.MipSlice = 0;
	vpovdesc.ViewDimension = D3D11_VPOV_DIMENSION::D3D11_VPOV_DIMENSION_TEXTURE2D;
	vpovdesc.Texture2D = vpovtex2d;
	hr = p_videodevice->CreateVideoProcessorOutputView(p_outputtex, p_vpe, &vpovdesc, &p_vpov);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create Video Processor Output View");
	}

	ZeroMemory(&vpstream, sizeof(vpstream));
	vpstream.Enable = true;
	vpstream.pInputSurface = p_vpiv;
	vpstream.OutputIndex = 0;
	vpstream.InputFrameOrField = 0;
	vpstream.PastFrames = 0;
	vpstream.FutureFrames = 0;
	vpstream.ppPastSurfaces = NULL;
	vpstream.ppFutureSurfaces = NULL;
	vpstream.ppPastSurfacesRight = NULL;
	vpstream.ppFutureSurfacesRight = NULL;

	TRM::Output::debug("Finished updating video processor textures.");
}

void ImageStream::CreateNV12ImageDataBuffer()
{
	image_data_buffer_mutex_NV12.lock();
	imagedata_NV12.clear();
	int nv12bytes = ceil(image_width*image_height*1.5); //12 bits per pixel for NV12
	imagedata_NV12.resize(nv12bytes);
	for (int n = 0; n < nv12bytes; n++)
	{
		imagedata_NV12[n] = (unsigned char)(((float)rand() / (float)RAND_MAX) * 255);
	}
	image_data_buffer_mutex_NV12.unlock();
}

void ImageStream::SetTextureParameters(ID3D11Device* device, float width)
{
	image_params_initialized = false;

	Transform_Transition::TransformState last_transition = model.GetFinalTransform();
	
	float height = width / image_width*image_height;

	//Frame mesh
	std::vector<unsigned long> frame_indices;
	std::vector<VertexType_col> frame_vertices;

	VertexType_col frame_vert;
	frame_vert.color = XMFLOAT4(1, 1, 1, 1);
	frame_vert.position = XMFLOAT3(0, 0, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(width, 0, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(0, height, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(width, height, 0);
	frame_vertices.push_back(frame_vert);

	frame_indices.push_back(0);
	frame_indices.push_back(1);
	frame_indices.push_back(1);
	frame_indices.push_back(3);
	frame_indices.push_back(3);
	frame_indices.push_back(2);
	frame_indices.push_back(2);
	frame_indices.push_back(0);

	mesh_frame.Clear();
	mesh_frame.Update(device, frame_vertices, frame_indices);

	/*
	for (auto it = frame_vertices.begin(); it != frame_vertices.end(); it++)
	{
		it->color = XMFLOAT4(1, 0, 0, 1);
	}
	
	mesh_frame_selected.Clear();
	mesh_frame_selected.Update(device, frame_vertices, frame_indices);
	*/

	//Image mesh
	std::vector<unsigned long> image_indices;
	std::vector<VertexType_tex> image_vertices;

	VertexType_tex image_vert;
	image_vert.texture = XMFLOAT2(0, 1);
	image_vert.position = XMFLOAT3(0, 0, 0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(1, 1);
	image_vert.position = XMFLOAT3(width, 0, 0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(0, 0);
	image_vert.position = XMFLOAT3(0, height, 0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(1, 0);
	image_vert.position = XMFLOAT3(width, height, 0);
	image_vertices.push_back(image_vert);

	image_indices.push_back(0);
	image_indices.push_back(2);
	image_indices.push_back(1);
	image_indices.push_back(1);
	image_indices.push_back(2);
	image_indices.push_back(3);

	mesh_image.Clear();
	mesh_image.Update(device, image_vertices, image_indices);

	//Create Texture2D (dynamic buffer)
	//texture_parameters_mutex.lock();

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

	//Initialize the image transform
	RegularGrid::RegularGridSpatialParameters sp;
	sp.modelspace_is_righthanded = true;
	//sp.texturespace_is_righthanded = true;
	sp.model_directions[0] = XMFLOAT3(1, 0, 0);
	sp.model_directions[1] = XMFLOAT3(0, 1, 0);
	sp.model_directions[2] = XMFLOAT3(0, 0, 1);
	sp.model_origin = XMFLOAT3(0, 0, 0);
	sp.model_voxelcounts[0] = image_width;
	sp.model_voxelcounts[1] = image_height;
	sp.model_voxelcounts[2] = 1;
	sp.model_voxeldimensions = XMFLOAT3(width/(float)image_width, height/(float)image_height, 0.0001);
	sp.scale_ratio = 1.0;
	model.InitializeSpatialModel(device, sp);

	model.SetTransform(&(last_transition.transform));
	
	image_params_initialized = true;

	//texture_parameters_mutex.unlock();
}

void ImageStream::UpdateTexture(ID3D11DeviceContext* deviceContext)
{
	if (deviceContext != nullptr && !set_texture_parameters_flag) {
		if (update_texture_NV12)
		{
			image_data_buffer_mutex_NV12.lock();
			D3D11_MAPPED_SUBRESOURCE mapped;
			deviceContext->Map(tex_NV12, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);

			mapped.RowPitch = image_width;
			mapped.DepthPitch = image_height*image_width;
			memcpy(mapped.pData, imagedata_NV12.data(), imagedata_NV12.size());

			deviceContext->Unmap(tex_NV12, 0);
			image_data_buffer_mutex_NV12.unlock();
			//texture_parameters_mutex.unlock();
			//TRM::Output::debug("Texture updated.");
			update_texture_NV12 = false;
		}
	}
}

bool ImageStream::UpdateBuffers(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	if (!model.UpdateSpatialBuffer(deviceContext))
	{
		return false;
	}

	UpdateTexture(deviceContext);

	return true;
}

void ImageStream::InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT)
{
	// On devices that do support the D3D11_FEATURE_D3D11_OPTIONS3::
	// VPAndRTArrayIndexFromAnyShaderFeedingRasterizer optional feature
	// we can avoid using a pass-through geometry shader to set the render
	// target array index, thus avoiding any overhead that would be 
	// incurred by setting the geometry shader stage.
	//std::wstring vertexShaderFileName = m_usingVprtShaders ? L"ms-appx:///VprtVertexShader.cso" : L"ms-appx:///VertexShader.cso";

	//New shaders and textureinputelements are needed here...
	std::wstring vertexShaderFileName_texture = devicesupportsVPRT ? L"ms-appx:///ImageStream_VPRTVertexShader.cso" : L"ms-appx:///ImageStream_VertexShader.cso";
	std::wstring pixelShaderFileName_texture = L"ms-appx:///ImageStream_PixelShader.cso";
	std::wstring geometryShaderFileName_texture = L"ms-appx:///ImageStream_GeometryShader.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC texture_input_description;
	texture_input_description.SemanticName = "TEXCOORD";
	texture_input_description.SemanticIndex = 0;
	texture_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	texture_input_description.InputSlot = 0;
	texture_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	texture_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	texture_input_description.InstanceDataStepRate = 0;

	static const D3D11_INPUT_ELEMENT_DESC textureinputelements[] =
	{
		vertex_input_description,
		texture_input_description
	};

	t_shader_hl.InitializeAsynchronously(device, textureinputelements, ARRAYSIZE(textureinputelements), vertexShaderFileName_texture, geometryShaderFileName_texture, pixelShaderFileName_texture, devicesupportsVPRT);

	std::wstring pixelShaderFileName_textureNV12 = L"ms-appx:///ImageStream_PixelShader_NV12.cso";
	tNV12_shader_hl.InitializeAsynchronously(device, textureinputelements, ARRAYSIZE(textureinputelements), vertexShaderFileName_texture, geometryShaderFileName_texture, pixelShaderFileName_textureNV12, devicesupportsVPRT);

	std::wstring vertexShaderFileName_color = devicesupportsVPRT ? L"ms-appx:///VPRTVertexShader.cso" : L"ms-appx:///VertexShader.cso";
	std::wstring pixelShaderFileName_color = L"ms-appx:///PixelShader.cso";
	std::wstring geometryShaderFileName_color = L"ms-appx:///LineGeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC colorinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::color_input_description()
	};
	cline_shader_hl.InitializeAsynchronously(device, colorinputelements, ARRAYSIZE(colorinputelements), vertexShaderFileName_color, geometryShaderFileName_color, pixelShaderFileName_color, devicesupportsVPRT);

	std::wstring vertexShaderFileName_color_nomodeltransform = devicesupportsVPRT ? L"ms-appx:///VPRTVertexShader_NoModelTransform.cso" : L"ms-appx:///VertexShader_NoModelTransform.cso";
	cline_shader_hl_notransform.InitializeAsynchronously(device, colorinputelements, ARRAYSIZE(colorinputelements), vertexShaderFileName_color_nomodeltransform, geometryShaderFileName_color, pixelShaderFileName_color, devicesupportsVPRT);
}

ID3D11SamplerState * ImageStream::GetSamplerState(ID3D11Device * dev)
{
	return sampler;
}

ID3D11SamplerState * ImageStream::CreateSamplerState(ID3D11Device * dev)
{
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = 0; //D3D11_FLOAT32_MAX;

	ID3D11SamplerState* retval;
	dev->CreateSamplerState(&samplerDesc, &retval);
	return retval;
}

HRESULT ImageStream::FindBOBProcessorIndex(DWORD * pIndex)
{
	HRESULT hr = S_OK;
	D3D11_VIDEO_PROCESSOR_CAPS caps = {};
	D3D11_VIDEO_PROCESSOR_RATE_CONVERSION_CAPS convCaps = {};
	
	*pIndex = 0;
	hr = p_vpe->GetVideoProcessorCaps(&caps);
	if (FAILED(hr))
	{
		return hr;
	}

	for (DWORD i = 0; i < caps.RateConversionCapsCount; i++)
	{
		hr = p_vpe->GetVideoProcessorRateConversionCaps(i, &convCaps);
		if (FAILED(hr))
		{
			return hr;
		}

		// Check the caps to see which deinterlacer is supported
		if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_DEINTERLACE_BOB) != 0)
		{
			TRM::Output::debug("BOB blend video processor found.");
			*pIndex = i;
			return hr;
		}
		else if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_DEINTERLACE_BLEND) != 0)
		{
			TRM::Output::debug("Deinterlace blend video processor found.");
		}
		else if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_DEINTERLACE_ADAPTIVE) != 0)
		{
			TRM::Output::debug("Deinterlace adaptive video processor found.");
		}
		else if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_DEINTERLACE_MOTION_COMPENSATION) != 0)
		{
			TRM::Output::debug("Deinterlace motion compensated video processor found.");
		}
		else if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_INVERSE_TELECINE) != 0)
		{
			TRM::Output::debug("Inverse telecine video processor found.");
		}
		else if ((convCaps.ProcessorCaps & D3D11_VIDEO_PROCESSOR_PROCESSOR_CAPS_FRAME_RATE_CONVERSION) != 0)
		{
			TRM::Output::debug("Frame rate conversion video processor found.");
		}
	}

	return E_FAIL;
}

void ImageStream::ReleaseResources()
{
	resources_initialized = false;
	model.ReleaseResources();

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

void ImageStream::SetOrientation(DirectX::XMFLOAT3 new_position, Windows::Perception::People::HeadPose ^ head, long long currenttime)
{
	TRM::Output::debug("Setting orientation.");
	float3 f = head->ForwardDirection;
	DirectX::XMFLOAT3 cam_forward = DirectX::XMFLOAT3(f.x, f.y, f.z);
	float3 u = head->UpDirection;
	DirectX::XMFLOAT3 cam_up = DirectX::XMFLOAT3(u.x, u.y, u.z);

	Transform_Transition::TransformParameters transform;
	transform.position = new_position;
	transform.head_view_when_positioned.Set(XMFLOAT3(0, 0, 0), cam_forward, cam_up);
	transform.inherent_model_rotation = default_orientation_view;
	
	model.SetTransform(&transform, currenttime, 10000000);
}

void ImageStream::SetOrientation(PerspectiveTransform * head_perspective, long long currenttime)
{
	Transform_Transition::TransformState ts_f = model.GetFinalTransform();

	ts_f.transform.head_view_when_positioned.Set(XMFLOAT3(0, 0, 0), head_perspective->GetForward(), head_perspective->GetUp());
	ts_f.transform.inherent_model_rotation = default_orientation_view;

	model.SetTransform(&(ts_f.transform), currenttime, 10000000);
}

void ImageStream::EnableRendering()
{
	rendering_enabled = true;
}

void ImageStream::DisableRendering()
{
	rendering_enabled = false;
}

bool ImageStream::RenderingEnabled()
{
	return rendering_enabled;
}

void ImageStream::Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args)
{
	//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
	//SpatialPointerPose^ spp = args->TryGetPointerPose(this->coordinateSystem); //This is preferred. This is the position when the gesture was detected.

	if (args->TapCount == 1)
	{
		switch (imode)
		{
		case Moving:
			if (this->model.IsIntersected())
			{
				model.ToggleHeadAttachment();
			}
			break;
		case Default:
			break;
		}
		//image_stream->EnableRendering();
		//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
		//image_stream->SetOrientation(meters_ahead(spp, 0.5f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
	}
	if (args->TapCount == 2)
	{
		
	}
}

void ImageStream::SourceDetected(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	menu.Show(args->State->Timestamp->TargetTime.UniversalTime);
}

void ImageStream::SourcePressed(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
}

void ImageStream::SourceReleased(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
}

void ImageStream::SourceLost(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	menu.Hide(args->State->Timestamp->TargetTime.UniversalTime);
}

void ImageStream::NavigationStarted(SpatialGestureRecognizer ^ sender, SpatialNavigationStartedEventArgs ^ args)
{
	last_scroll_value = 0;

	switch (imode)
	{
	case InteractionMode::Rotation:
		break;
	default:
		TRM::Output::debug("Undefined interaction mode.");
		break;
	}
}

void ImageStream::NavigationUpdated(SpatialGestureRecognizer ^ sender, SpatialNavigationUpdatedEventArgs ^ args)
{
	float3 delta = args->NormalizedOffset - last_scroll_value;
	last_scroll_value = args->NormalizedOffset;

	switch (imode)
	{
	case InteractionMode::Moving:
		model.SpatialManipulable::DeltaDistanceFromHead(delta.z);
		break;
	case InteractionMode::Rotation:
		model.Rotate(XMFLOAT3(0, delta.y, delta.x));
		break;
	case InteractionMode::Scaling:
		model.AdjustScale(1.0f + delta.y);
		break;
	default:
		TRM::Output::debug("Undefined interaction mode.");
		break;
	}
}

void ImageStream::NavigationCompleted(SpatialGestureRecognizer ^ sender, SpatialNavigationCompletedEventArgs ^ args)
{
}

void ImageStream::NavigationCanceled(SpatialGestureRecognizer ^ sender, SpatialNavigationCanceledEventArgs ^ args)
{
}

void ImageStream::ButtonAction(long long currenttime, Button* button)
{
	switch (button->GetButtonType())
	{
	case ButtonType::Move:
		imode = Moving;
		menu.ModeChange(button->GetButtonType());
		break;
	case ButtonType::Rotate:
		imode = Rotation;
		menu.ModeChange(button->GetButtonType());
		break;
	case ButtonType::Scale:
		imode = Scaling;
		menu.ModeChange(button->GetButtonType());
		break;
	case ButtonType::None:
		imode = None;
		menu.ModeChange(button->GetButtonType());
		break;
	case ButtonType::Face_Me:
		face_me_flag = true;
		break;
	case ButtonType::Lock:
	{
		model.SetPerspectiveLock(button->ToggledOn());
		break;
	}
	case ButtonType::Save:
		model.SaveScaleFactor();
		break;
	case ButtonType::Load:
		model.LoadScaleFactor();
		break;
	}
}


void ImageStream::HandleTCPCommand(SOCKET command_received_socket, int command, std::vector<char> data)
{
	int len;
	int* data_as_ints;
	const XMFLOAT3* data_as_xmfloat3;

	switch (command)
	{
	case ImageStream_TCPConstants::Commands::handshake:
		//Do nothing. Just keeps the TCP connection alive.
		break;
	case ImageStream_TCPConstants::Commands::set_image_parameters:
		len = data.size() / sizeof(int);
		data_as_ints = (int*)data.data();
		image_width = data_as_ints[0];
		image_height = data_as_ints[1];
		CreateNV12ImageDataBuffer();
		Update_MJPEGtoNV12_SoftwareVideoDecoder();
		UDP::Reset();
		set_texture_parameters_flag = true;
		accepting_image_updates = true;
		break;
		/*
	case ImageStream_TCPConstants::Commands::update_image_dataNV12:
		//TRM::Output::debug("Received NV12 image.");
		if (!set_texture_parameters_flag)
		{
			image_data_buffer_mutex_NV12.lock();
			imagedata_NV12.assign(data.data(), data.data()+data.size());
			image_data_buffer_mutex_NV12.unlock();
			update_texture_NV12 = true;
		}
		break;
	case ImageStream_TCPConstants::Commands::update_image_dataH264:
		if (!set_texture_parameters_flag)
		{
			if(DecodeH264((unsigned char*)data.data(), data.size()))
			{
				update_texture_NV12 = true;
			}
		}
		break;
	case ImageStream_TCPConstants::Commands::update_image_dataMJPG:
		if (!set_texture_parameters_flag)
		{
			if (DecodeMJPEG((unsigned char*)data.data(), data.size()))
			{
				update_texture_NV12 = true;
			}
		}
		break;
		*/
	default:
		TRM::Output::debug("Unrecognized command " + TRM::Strings::tostring(command));
		break;
	}
}

void ImageStream::HandleUDPCommand(int command, const char* data, int data_length)
{
	int len;
	int* data_as_ints;
	const XMFLOAT3* data_as_xmfloat3;

	switch (command)
	{
	case ImageStream_TCPConstants::Commands::update_image_dataNV12:
		//TRM::Output::debug("Received NV12 image.");
		if (!set_texture_parameters_flag && accepting_image_updates)
		{
			image_data_buffer_mutex_NV12.lock();
			imagedata_NV12.assign((const byte*)data, (const byte*)(data + data_length));
			image_data_buffer_mutex_NV12.unlock();
			update_texture_NV12 = true;
		}
		break;
	case ImageStream_TCPConstants::Commands::update_image_dataH264:
		if (!set_texture_parameters_flag && accepting_image_updates)
		{
			if(DecodeH264((unsigned char*)data, data_length))
			{
				update_texture_NV12 = true;
			}
		}
		break;
	case ImageStream_TCPConstants::Commands::update_image_dataMJPG:
		if (!set_texture_parameters_flag && accepting_image_updates)
		{
			if (DecodeMJPEG((unsigned char*)data, data_length))
			{
				update_texture_NV12 = true;
			}
		}
		break;
	default:
		TRM::Output::debug("Unrecognized command " + TRM::Strings::tostring(command));
		break;
	}
}

void ImageStream::Create_h264toNV12_SoftwareVideoDecoder()
{
	UINT32 results_count;
	IMFActivate** results;
	MFT_REGISTER_TYPE_INFO input_decoderInfo;
	input_decoderInfo.guidMajorType = MFMediaType_Video;
	input_decoderInfo.guidSubtype = MFVideoFormat_H264;
	MFT_REGISTER_TYPE_INFO output_decoderInfo;
	output_decoderInfo.guidMajorType = MFMediaType_Video;
	output_decoderInfo.guidSubtype = MFVideoFormat_NV12;

	bool decoder_created = false;

	HRESULT hr = MFTEnumEx(MFT_CATEGORY_VIDEO_DECODER, MFT_ENUM_FLAG_ALL, &input_decoderInfo, &output_decoderInfo, &results, &results_count);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't enumerate video decoders.");
	}
	if (results_count <= 0) {
		TRM::Output::console("No H.264 decoder found.");
	}
	else
	{
		TRM::Output::console(TRM::Strings::tostring(results_count) + " decoders found.");
		decoder_created = CreateSoftweVideoDecoderFromActivate(results, results_count, &p_MFh264decoder);
	}
	for (UINT32 n = 0; n < results_count; n++)
	{
		results[n]->ShutdownObject();
		results[n]->Release();
		results[n] = nullptr;
	}
	CoTaskMemFree(results);

	if (decoder_created)
	{
		DWORD flags=0;

		IMFMediaType* inputtype;
		hr = MFCreateMediaType(&inputtype);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't create media type.");
		}
		inputtype->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
		inputtype->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);

		hr = inputtype->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't set sample independence.");
		}

		hr=p_MFh264decoder->SetInputType(0, inputtype, flags);
		if (hr != S_OK)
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
		hr = p_MFh264decoder->GetOutputAvailableType(0, 0, &outputtype);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't get output available type.");
		}
		hr = p_MFh264decoder->SetOutputType(0, outputtype, flags);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't set output type.");
		}
		MFT_INPUT_STREAM_INFO pISinfo;
		hr = p_MFh264decoder->GetInputStreamInfo(0, &pISinfo);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't get Input Stream info.");
		}
		else
		{
			TRM::Output::debug("cbSize = " + TRM::Strings::tostring(pISinfo.cbSize));
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_WHOLE_SAMPLES)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_WHOLE_SAMPLES");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_SINGLE_SAMPLE_PER_BUFFER)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_SINGLE_SAMPLE_PER_BUFFER");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_FIXED_SAMPLE_SIZE)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_FIXED_SAMPLE_SIZE");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_HOLDS_BUFFERS)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_HOLDS_BUFFERS");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_DOES_NOT_ADDREF)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_DOES_NOT_ADDREF");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_REMOVABLE)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_REMOVABLE");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_OPTIONAL)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_OPTIONAL");
			}
			if (pISinfo.dwFlags & MFT_INPUT_STREAM_PROCESSES_IN_PLACE)
			{
				TRM::Output::debug("MFT_INPUT_STREAM_PROCESSES_IN_PLACE");
			}
		}

		if (decoder_created)
		{
			IMFAttributes* pattributes;
			hr = p_MFh264decoder->GetAttributes(&pattributes);
			if (hr != S_OK)
			{
				TRM::Output::debug("Couldn't get attributes.");
			}
			BOOL lowlatency = true;
			hr = pattributes->SetUINT32(MF_LOW_LATENCY, lowlatency);
			if (hr != S_OK)
			{
				TRM::Output::debug("Couldn't set low latency mode.");
			}

			if (pattributes)
			{
				pattributes->Release();
				pattributes = nullptr;
			}
		}
	}
}

bool ImageStream::CreateSoftweVideoDecoderFromActivate(IMFActivate** decoders, UINT32 decoder_count, IMFTransform** p_videodecoder)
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

bool ImageStream::Create_h264toNV12_HardwareVideoDecoder(ID3D11Device * device)
{
	if (p_videodecoder)
	{
		p_videodecoder->Release();
		p_videodecoder = nullptr;
	}
	HRESULT hr;
	hr = device->QueryInterface<ID3D11VideoDevice>(&p_videodevice);
	if (hr != S_OK)
	{
		TRM::Output::debug("Could not create video device. Cannot create video processor context.");
		return false;
	}

	unsigned int videodecodercount = p_videodevice->GetVideoDecoderProfileCount();
	//This returned zero on the AMD laptop. Just go with software video decoding for now.
	D3D11_VIDEO_DECODER_DESC video_decoder_description;
	video_decoder_description.SampleHeight = image_height;
	video_decoder_description.SampleWidth = image_width;
	video_decoder_description.OutputFormat = DXGI_FORMAT::DXGI_FORMAT_NV12;
	for (unsigned int n = 0; n < videodecodercount; n++)
	{
		GUID decoderprofile;
		p_videodevice->GetVideoDecoderProfile(n, &decoderprofile);
		video_decoder_description.Guid = decoderprofile;

		//Although documentation doesn't specify it, these GUIDs don't seem to be defined in UWP
		//This is the current dead end for finding a hardware decoder for the hololens...
		//D3D11_DECODER_PROFILE_H264_IDCT_tesNOFGT
		//D3D11_DECODER_PROFILE_H264_MOCOMP_NOFGT;
		//D3D11_DECODER_PROFILE_H264_VLD_NOFGT;

		/*
		if (decoderprofile == D3D11_DECODER_PROFILE_H264_IDCT_NOFGT)
		{
			TRM::Output::debug("Found an IDCT hardware decoder.");
		}
		else if (decoderprofile == D3D11_DECODER_PROFILE_H264_MOCOMP_NOFGT)
		{
			TRM::Output::debug("Found a MOCOMP hardware decoder.");
		}
		else if (decoderprofile == D3D11_DECODER_PROFILE_H264_VLD_NOFGT)
		{
			TRM::Output::debug("Found a VLD hardware decoder.");
		}
		*/

		GUID testguid;
		testguid.Data1 = 0x1b81be66;
		testguid.Data2 = 0xa0c7;
		testguid.Data3 = 0x11d3;
		testguid.Data4[0] = 0xb9;
		testguid.Data4[1] = 0x84;
		testguid.Data4[2] = 0x00;
		testguid.Data4[3] = 0xc0;
		testguid.Data4[4] = 0x4f;
		testguid.Data4[5] = 0x2e;
		testguid.Data4[6] = 0x73;
		testguid.Data4[7] = 0xc5;

		if (decoderprofile == testguid)
		{
			TRM::Output::debug("Found IDCT hardware decoder.");
			bool result = CreateHardwareDecoderFromDescription(p_videodevice, video_decoder_description);
			if (result)
			{
				TRM::Output::debug("Success.");
				return true;
			}
			else
			{
				TRM::Output::debug("Failure.");
			}
		}
	}
	return false;
}

bool ImageStream::CreateHardwareDecoderFromDescription(ID3D11VideoDevice * vd, D3D11_VIDEO_DECODER_DESC decoderdescription)
{
	HRESULT hr;
	unsigned int configcount;
	hr = vd->GetVideoDecoderConfigCount(&decoderdescription, &configcount);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't get video configuration count.");
		return false;
	}
	for (unsigned int n = 0; n < configcount; n++)
	{
		D3D11_VIDEO_DECODER_CONFIG config;
		hr = vd->GetVideoDecoderConfig(&decoderdescription, n, &config);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't get video decoder configuration.");
		}
		else
		{
			TRM::Output::debug("Configuration found for this decoder. Attempting creation.");
			hr=vd->CreateVideoDecoder(&decoderdescription, &config, &p_videodecoder);
			if (hr != S_OK)
			{
				TRM::Output::debug("Couldn't created decoder.");
			}
			else
			{
				TRM::Output::debug("Hardware decoder created.");
				return true;
			}
		}
	}
	return false;
}

bool ImageStream::DecodeH264(unsigned char * data, int data_length)
{
	HRESULT hr;

	IMFSample * pH264sample = nullptr;

	IMFMediaBuffer* pmedbufH264 = nullptr;

	bool continue_function = true;

	if (continue_function)
	{
		hr = MFCreateSample(&pH264sample);
		if (hr != S_OK)
		{
			TRM::Output::console("Error creating sample.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		hr = MFCreateMemoryBuffer(data_length, &pmedbufH264);
		if (hr != S_OK)
		{
			TRM::Output::console("Error creating memory buffer.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		hr = pH264sample->RemoveAllBuffers();
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't remove buffers.");
			continue_function = false;
		}

		long currentesampletime = TRM::Time::millis();
		hr = pH264sample->SetSampleTime(currentesampletime);
		if (hr != S_OK)
		{
			TRM::Output::console("Error setting sample time.");
			continue_function = false;
		}
		hr = pH264sample->SetSampleDuration(currentesampletime - lastsampletime);
		lastsampletime = currentesampletime;
		if (hr != S_OK)
		{
			TRM::Output::console("Error setting sample duration.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		BYTE* p_dest;
		DWORD maxsize = 0;
		DWORD length = 0;
		hr = pmedbufH264->Lock(&p_dest, &maxsize, &length);
		if (hr != S_OK)
		{
			TRM::Output::console("Error locking buffer.");
			continue_function = false;
		}

		memcpy(p_dest, data, data_length);

		hr = pmedbufH264->Unlock();
		if (hr != S_OK)
		{
			TRM::Output::console("Error unlocking buffer.");
			continue_function = false;
		}

		hr = pmedbufH264->SetCurrentLength(data_length);
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't set buffer length.");
			continue_function = false;
		}

		hr = pH264sample->AddBuffer(pmedbufH264);
		if (hr != S_OK)
		{
			TRM::Output::console("Error adding buffer.");
			continue_function = false;
		}
	}

	if (continue_function)
	{
		//These aren't in the sample...
		/*
		UINT64 vpt;
		hr = pH264sample->GetUINT64(MFSampleExtension_VideoEncodePictureType, &vpt);
		if (hr != S_OK)
		{
		TRM::Output::console("Error getting MFSampleExtension_VideoEncodePictureType.");
		continue_function = false;
		}
		UINT64 veqp;
		hr = pH264sample->GetUINT64(MFSampleExtension_VideoEncodeQP, &veqp);
		if (hr != S_OK)
		{
		TRM::Output::console("Error getting MFSampleExtension_VideoEncodeQP.");
		continue_function = false;
		}
		UINT32 cleanpoint;
		hr = pH264sample->GetUINT32(MFSampleExtension_CleanPoint, &cleanpoint);
		if (hr != S_OK)
		{
		TRM::Output::console("Error getting MFSampleExtension_CleanPoint.");
		continue_function = false;
		}
		*/

		/* Not sure this is right.
		hr = pH264sample->SetUINT32(MFSampleExtension_CleanPoint, TRUE);
		if (hr != S_OK)
		{
		TRM::Output::console("Error setting MFSampleExtension_CleanPoint.");
		continue_function = false;
		}
		*/
	}

	//Process output to avoid skipping inputs
	if (continue_function)
	{
		ProcessH264Output();
	}

	if (continue_function)
	{
		DWORD inputstatus;
		p_MFh264decoder->GetInputStatus(0, &inputstatus);
		if (hr != S_OK)
		{
			TRM::Output::console("Couldn't get input status.");
			continue_function = false;
		}
		else if (inputstatus != MFT_INPUT_STATUS_ACCEPT_DATA)
		{
			TRM::Output::console("Decoder isn't accepting input.");
			continue_function = false;
		}

		LONGLONG testtimestamp;
		pH264sample->GetSampleTime(&testtimestamp);
		TRM::Output::debug("h264 sample time stampe is " + TRM::Strings::tostring(testtimestamp));

		hr = p_MFh264decoder->ProcessInput(0, pH264sample, 0);
		if (hr == MF_E_NOTACCEPTING)
		{
			TRM::Output::console("Not accepting more input. Output must be processed.");
		}
		else if (hr != S_OK)
		{
			TRM::Output::console("Error processing input.");
			continue_function = false;
		}
	}

	//Process output again for now. Maybe can eventually do away with one call to Processoutput from this function.
	if (continue_function)
	{
		ProcessH264Output();
	}

	if (pH264sample)
	{
		pH264sample->Release();
		pH264sample = nullptr;
	}

	if (pmedbufH264)
	{
		pmedbufH264->Release();
		pmedbufH264 = nullptr;
	}
	return true;
}

bool ImageStream::ProcessH264Output()
{
	bool continue_function = true;
	bool success = false;
	HRESULT hr;

	IMFSample * pNV12sample = nullptr;
	IMFMediaType* poutputtype = nullptr;
	IMFMediaBuffer* pbackbuffer = nullptr;

	DWORD outputstatus;
	hr = p_MFh264decoder->GetOutputStatus(&outputstatus);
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
	hr = p_MFh264decoder->GetOutputStreamInfo(0, &osi);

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
		
		hr = p_MFh264decoder->GetOutputCurrentType(0, &poutputtype);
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
			hr = p_MFh264decoder->ProcessOutput(0, 1, &pNV12data, &dwDSPStatus);
			if (hr == E_FAIL)
			{
				TRM::Output::debug("Not sure why process output is failing here.");
				continue_function = false;
			}
			else if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT)
			{
				TRM::Output::console("Building H.264 buffer.");
				continue_function = false;
				keep_processing = false;
			}
			else if (hr == MF_E_TRANSFORM_STREAM_CHANGE)
			{
				TRM::Output::console("Stream renegotiation required.");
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
				continue_function = false;
				HandleH264StreamChange();
				if (continue_function)
				{
					TRM::Output::console("Stream changed.");
					
				}
				else
				{
					TRM::Output::console("Error processing output.");
				}
			}
		}

		if (valid_image_acquired)
		{
			image_data_buffer_mutex_NV12.lock();
			success = MF_Functions::sample_to_array_uncompressedgeneric(&imagedata_NV12, pNV12data.pSample, MFVideoFormat_NV12, image_width, image_height);
			image_data_buffer_mutex_NV12.unlock();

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

bool ImageStream::HandleH264StreamChange()
{
	HRESULT hr;
	bool retval = true;

	//https://msdn.microsoft.com/en-us/library/windows/desktop/ms699875(v=vs.85).aspx
	TRM::Output::console("New output streams created.");
	DWORD instreamcount;
	DWORD outstreamcount;
	p_MFh264decoder->GetStreamCount(&instreamcount, &outstreamcount);
	std::vector<DWORD> instreamIDs(instreamcount);
	std::vector<DWORD> outstreamIDs(outstreamcount);
	p_MFh264decoder->GetStreamIDs(instreamcount, instreamIDs.data(), outstreamcount, outstreamIDs.data());

	IMFMediaType* outputtype;
	hr = MFCreateMediaType(&outputtype);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't create media type.");
		retval = false;
	}
	outputtype->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	outputtype->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);

	for (auto it = outstreamIDs.begin(); it != outstreamIDs.end(); it++)
	{
		hr = p_MFh264decoder->GetOutputAvailableType(*it, 0, &outputtype);
		if (hr != S_OK)
		{
			TRM::Output::debug("Couldn't get output available type during stream change.");
			retval = false;
		}
		else
		{
			hr = p_MFh264decoder->SetOutputType(*it, outputtype, 0);
			if (hr == S_OK)
			{
				break;
			}
			else
			{
				TRM::Output::debug("Couldn't set output available type during stream change.");
				retval = false;
			}
		}
	}

	IMFAttributes* pattributes;
	hr = p_MFh264decoder->GetAttributes(&pattributes);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't get attributes.");
	}
	BOOL lowlatency = true;
	hr = pattributes->SetUINT32(MF_LOW_LATENCY, lowlatency);
	if (hr != S_OK)
	{
		TRM::Output::debug("Couldn't set low latency mode.");
	}

	if (pattributes)
	{
		pattributes->Release();
		pattributes = nullptr;
	}

	if (outputtype)
	{
		outputtype->Release();
		outputtype = nullptr;
	}

	return retval;
}

void ImageStream::Create_MJPEGtoNV12_SoftwareVideoDecoder()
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
	}
	if (results_count <= 0) {
		TRM::Output::console("No MJPG decoder found.");
	}
	else
	{
		TRM::Output::console(TRM::Strings::tostring(results_count) + " decoders found.");
		decoder_created = CreateSoftweVideoDecoderFromActivate(results, results_count, &p_MF_MJPEGdecoder);
	}
	for (UINT32 n = 0; n < results_count; n++)
	{
		results[n]->ShutdownObject();
		results[n]->Release();
		results[n] = nullptr;
	}
	CoTaskMemFree(results);
}

void ImageStream::Update_MJPEGtoNV12_SoftwareVideoDecoder()
{
	if (!p_MF_MJPEGdecoder)
	{
		TRM::Output::debug("No valid MJPEG decoder.");
		return;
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

bool ImageStream::DecodeMJPEG(unsigned char * data, int data_length)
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

		memcpy(p_dest, data, data_length);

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
		success=ProcessMJPGOutput();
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

bool ImageStream::ProcessMJPGOutput()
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
			image_data_buffer_mutex_NV12.lock();
			success = MF_Functions::sample_to_array_uncompressedgeneric(&imagedata_NV12, pNV12data.pSample, MFVideoFormat_NV12, image_width, image_height);
			image_data_buffer_mutex_NV12.unlock();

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