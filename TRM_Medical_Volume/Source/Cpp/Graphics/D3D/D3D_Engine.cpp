#include "D3D_Engine.h"

D3D_Engine::D3D_Engine_Components::D3D_Engine_Components()
{
}

D3D_Engine::D3D_Engine_Components::~D3D_Engine_Components()
{
	ReleaseResources();
}

void D3D_Engine::D3D_Engine_Components::ReleaseResources()
{
	// Before shutting down set to windowed mode or when you release the swap chain it will throw an exception.
	if (swapChain)
	{
		swapChain->SetFullscreenState(false, NULL);
	}

	if (rasterState)
	{
		rasterState->Release();
		rasterState = nullptr;
	}

	if (depthStencilView)
	{
		depthStencilView->Release();
		depthStencilView = nullptr;
	}

	if (depthStencilState)
	{
		depthStencilState->Release();
		depthStencilState = nullptr;
	}

	if (depthStencilBuffer)
	{
		depthStencilBuffer->Release();
		depthStencilBuffer = nullptr;
	}

	if (renderTargetView)
	{
		renderTargetView->Release();
		renderTargetView = nullptr;
	}

	if (context)
	{
		context->Release();
		context = nullptr;
	}

	if (device)
	{
		device->Release();
		device = nullptr;
	}

	if (swapChain)
	{
		swapChain->Release();
		swapChain = nullptr;
	}
}

D3D_Engine::D3D_Engine()
{
}

D3D_Engine::~D3D_Engine()
{
	ReleaseResources();
}

void D3D_Engine::ReleaseResources()
{
	if (buffer_matrices)
	{
		buffer_matrices->Release();
		buffer_matrices = nullptr;
	}
}

bool D3D_Engine::Initialize_Components(D3D_Engine_Configuration config)
{
	this->config = config;

	HRESULT result;

	// Create a DirectX graphics interface factory.
	IDXGIFactory2* factory;
	result = CreateDXGIFactory(__uuidof(IDXGIFactory2), (void**)&factory);
	if (FAILED(result))
	{
		TRM::Output::debug("DXGI Factory creation failed");
		return false;
	}

	IDXGIAdapter* adapter;
	result = factory->EnumAdapters(0, &adapter);
	if (FAILED(result))
	{
		TRM::Output::debug("DXGI adapter creation failed");
		return false;
	}

	// Enumerate the primary adapter output (monitor).
	IDXGIOutput* adapterOutput;
	result = adapter->EnumOutputs(0, &adapterOutput);
	if (FAILED(result))
	{
		TRM::Output::debug("DXGI output creation failed");
		return false;
	}

	DXGI_FORMAT desiredmode;
	unsigned int numModes;
	//desiredmode = DXGI_FORMAT_R16_FLOAT; //Doesn't work
	desiredmode = DXGI_FORMAT_R8G8B8A8_UNORM; //Works. Original from rastertek tutorial. This was also used in the old slimdx program.
											  //desiredmode = DXGI_FORMAT_D32_FLOAT; //Doesn't work
											  //desiredmode = DXGI_FORMAT_R32_FLOAT; //Doesn't work
											  //desiredmode = DXGI_FORMAT_D16_UNORM; //Doesn't work

	unsigned int frame_rate_numerator = 0;
	unsigned int frame_rate_denominator = 1;
	//Allow the swap chain to choose its own mode.
	/*
											  // Get the number of modes that fit the desiredmode display format for the adapter output (monitor).
	result = adapterOutput->GetDisplayModeList(desiredmode, DXGI_ENUM_MODES_INTERLACED, &numModes, NULL);
	if (FAILED(result))
	{
		TRM::Output::debug("Mode enumeration failed");
		return false;
	}

	// Create a list to hold all the possible display modes for this monitor/video card combination.
	DXGI_MODE_DESC* displayModeList;
	displayModeList = new DXGI_MODE_DESC[numModes];
	if (!displayModeList)
	{
		TRM::Output::debug("No display modes");
		return false;
	}

	// Now fill the display mode list structures.
	result = adapterOutput->GetDisplayModeList(desiredmode, DXGI_ENUM_MODES_INTERLACED, &numModes, displayModeList);
	if (FAILED(result))
	{
		TRM::Output::debug("Display mode listing failed");
		return false;
	}

	// Now go through all the display modes and find the one that matches the screen width and height.
	// When a match is found store the numerator and denominator of the refresh rate for that monitor.
	unsigned int i;
	TRM::Output::debug("Number of modes=" + TRM::Strings::tostring(numModes));

	bool displaymodefound = false;
	for (i = 0; i<numModes; i++)
	{
		if (displayModeList[i].Width == (unsigned int)config.width)
		{
			if (displayModeList[i].Height == (unsigned int)config.height)
			{
				displaymodefound = true;
				numerator = displayModeList[i].RefreshRate.Numerator;
				denominator = displayModeList[i].RefreshRate.Denominator;
			}
		}
	}
	if (displaymodefound) {
		TRM::Output::debug("Display mode found.");
	}
	else {
		TRM::Output::debug("Display mode not found. Exiting");
		return false;
	}

	// Release the display mode list.
	delete[] displayModeList;
	displayModeList = nullptr;
	*/

	// Get the adapter (video card) description.
	DXGI_ADAPTER_DESC adapterDesc;
	result = adapter->GetDesc(&adapterDesc);
	if (FAILED(result))
	{
		TRM::Output::debug("Adapter description creation failed");
		return false;
	}

	// Store the dedicated video card memory in megabytes.
	config.videoCardMemory = (int)(adapterDesc.DedicatedVideoMemory / 1024 / 1024);
	unsigned long long stringLength;
	int error;
	// Convert the name of the video card to a character array and store it.
	//error = wcstombs_s(&stringLength, videoCardDescription, 128, adapterDesc.Description, 128);
	error = wcstombs_s((size_t*)&stringLength, config.videoCardDescription, adapterDesc.Description, (size_t)128);
	if (error != 0)
	{
		return false;
	}
	TRM::Output::debug("Video card description: ");
	TRM::Output::debug(config.videoCardDescription);

	

	// Initialize_Components the swap chain description.
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc;
	ZeroMemory(&swapChainDesc, sizeof(swapChainDesc));

	// Set to a single back buffer.
	swapChainDesc.BufferCount = 1;

	// Set the width and height of the back buffer.
	swapChainDesc.Width = config.width;
	swapChainDesc.Height = config.height;

	// Set regular 32-bit surface for the back buffer.
	swapChainDesc.Format = desiredmode;

	// Set the refresh rate of the back buffer.
	if (config.vsync_enabled)
	{
		//swapChainDesc.BufferDesc.RefreshRate.Numerator = frame_rate_numerator;
		//swapChainDesc.BufferDesc.RefreshRate.Denominator = frame_rate_denominator;
	}
	else
	{
		//swapChainDesc.BufferDesc.RefreshRate.Numerator = 0;
		//swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
	}

	// Set the usage of the back buffer.
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;

	// Set the handle for the window to render to.
	//swapChainDesc.OutputWindow = config.window_handle;
	
	// Turn multisampling off.
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;

	// Set to full screen or windowed mode.
	if (config.fullscreen)
	{
		//swapChainDesc.Windowed = false;
	}
	else
	{
		//swapChainDesc.Windowed = true;
	}

	// Set the scan line ordering and scaling to unspecified.
	//swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	//swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	
	// Discard the back buffer contents after presenting.
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	// Don't set the advanced flags.
	swapChainDesc.Flags = 0;

	D3D_FEATURE_LEVEL featureLevel;
	std::map<D3D_FEATURE_LEVEL, std::string> m;
	m[D3D_FEATURE_LEVEL_11_1] = "11.1";
	m[D3D_FEATURE_LEVEL_11_0] = "11.0";
	m[D3D_FEATURE_LEVEL_10_1] = "10.1";
	m[D3D_FEATURE_LEVEL_10_0] = "10.0";
	m[D3D_FEATURE_LEVEL_9_3] = "9.3";
	m[D3D_FEATURE_LEVEL_9_2] = "9.2";
	m[D3D_FEATURE_LEVEL_9_1] = "9.1";

	D3D_FEATURE_LEVEL MaxSupportedFeatureLevel = D3D_FEATURE_LEVEL_9_1;
	D3D_FEATURE_LEVEL FeatureLevels[] = {
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
		D3D_FEATURE_LEVEL_10_1,
		D3D_FEATURE_LEVEL_10_0,
		D3D_FEATURE_LEVEL_9_3,
		D3D_FEATURE_LEVEL_9_2,
		D3D_FEATURE_LEVEL_9_1
	};

	UINT deviceCreationFlags = D3D11_CREATE_DEVICE_DEBUG;

	// Create the swap chain, Direct3D device, and Direct3D device context.

	result = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, deviceCreationFlags, FeatureLevels, ARRAYSIZE(FeatureLevels),
		D3D11_SDK_VERSION, &(components.device), &MaxSupportedFeatureLevel, &(components.context));
	if (FAILED(result))
	{
		TRM::Output::debug("Device creation failed");
		return false;
	}

	result = factory->CreateSwapChainForHwnd(components.device, config.window_handle, &swapChainDesc, NULL, NULL, &(components.swapChain));

	// Release the adapter output.
	adapterOutput->Release();
	adapterOutput = nullptr;

	// Release the adapter.
	adapter->Release();
	adapter = nullptr;

	// Release the factory.
	factory->Release();
	factory = nullptr;

	if (FAILED(result))
	{
		TRM::Output::debug("Device and swap chain creation failed");
		return false;
	}

	TRM::Output::debug("Feature level is " + m.at(components.device->GetFeatureLevel()));
	TRM::Output::debug("Max feature level is " + m.at(MaxSupportedFeatureLevel));

	/*
	for (int d = 0; d <= DXGI_FORMAT_YUY2; d++)
	{
	UINT r;
	result=device->CheckFormatSupport((DXGI_FORMAT)d, &r);
	char buffer[33];
	itoa(d, buffer, 10);
	char tosend[255];
	*tosend = '\0';
	strcat(tosend, "Display mode supported: ");
	strcat(tosend, buffer);
	strcat(tosend, ", bitfield: ");
	itoa(r, buffer, 2);
	strcat(tosend, buffer);
	if (!FAILED(result) && r > 0) { TRM::odprintf(tosend); }
	}
	*/

	// Get the pointer to the back buffer.
	ID3D11Texture2D* backBufferPtr;
	result = components.swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&backBufferPtr);
	if (FAILED(result))
	{
		TRM::Output::debug("Swapchain getbuffer failed");
		return false;
	}

	// Create the render target view with the back buffer pointer.
	result = components.device->CreateRenderTargetView(backBufferPtr, NULL, &(components.renderTargetView));
	if (FAILED(result))
	{
		TRM::Output::debug("Rendertarget view creation failed");
		return false;
	}

	// Release pointer to the back buffer as we no longer need it.
	backBufferPtr->Release();
	backBufferPtr = nullptr;

	// Initialize_Components the description of the depth buffer.
	D3D11_TEXTURE2D_DESC depthBufferDesc;
	ZeroMemory(&depthBufferDesc, sizeof(depthBufferDesc));

	// Set up the description of the depth buffer.
	depthBufferDesc.Width = config.width;
	depthBufferDesc.Height = config.height;
	depthBufferDesc.MipLevels = 1;
	depthBufferDesc.ArraySize = 1;
	depthBufferDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depthBufferDesc.SampleDesc.Count = 1;
	depthBufferDesc.SampleDesc.Quality = 0;
	depthBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	depthBufferDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	depthBufferDesc.CPUAccessFlags = 0;
	depthBufferDesc.MiscFlags = 0;

	// Create the texture for the depth buffer using the filled out description.
	result = components.device->CreateTexture2D(&depthBufferDesc, NULL, &(components.depthStencilBuffer));
	if (FAILED(result))
	{
		TRM::Output::debug("Texture2D creation failed");
		return false;
	}

	// Initialize_Components the description of the stencil state.
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
	ZeroMemory(&depthStencilDesc, sizeof(depthStencilDesc));

	// Set up the description of the stencil state.
	depthStencilDesc.DepthEnable = true;
	depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS;

	depthStencilDesc.StencilEnable = true;
	depthStencilDesc.StencilReadMask = 0xFF;
	depthStencilDesc.StencilWriteMask = 0xFF;

	// Stencil operations if pixel is front-facing.
	depthStencilDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR;
	depthStencilDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

	// Stencil operations if pixel is back-facing.
	depthStencilDesc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_DECR;
	depthStencilDesc.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

	// Create the depth stencil state.
	result = components.device->CreateDepthStencilState(&depthStencilDesc, &(components.depthStencilState));
	if (FAILED(result))
	{
		TRM::Output::debug("Depth Stencil State creation failed");
		return false;
	}

	// Set the depth stencil state.
	components.context->OMSetDepthStencilState(components.depthStencilState, 1);

	// Initialize_Components the depth stencil view.
	D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc;
	ZeroMemory(&depthStencilViewDesc, sizeof(depthStencilViewDesc));

	// Set up the depth stencil view description.
	depthStencilViewDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depthStencilViewDesc.Texture2D.MipSlice = 0;

	// Create the depth stencil view.
	result = components.device->CreateDepthStencilView(components.depthStencilBuffer, &depthStencilViewDesc, &(components.depthStencilView));
	if (FAILED(result))
	{
		TRM::Output::debug("Depth stencil view creation failed");
		return false;
	}

	// Bind the render target view and depth stencil buffer to the output render pipeline.
	components.context->OMSetRenderTargets(1, &(components.renderTargetView), components.depthStencilView);

	// Setup the raster description which will determine how and what polygons will be drawn.
	D3D11_RASTERIZER_DESC rasterDesc;
	rasterDesc.AntialiasedLineEnable = false;
	rasterDesc.CullMode = D3D11_CULL_BACK;
	rasterDesc.DepthBias = 0;
	rasterDesc.DepthBiasClamp = 0.0f;
	rasterDesc.DepthClipEnable = true;
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.FrontCounterClockwise = false;
	rasterDesc.MultisampleEnable = false;
	rasterDesc.ScissorEnable = false;
	rasterDesc.SlopeScaledDepthBias = 0.0f;

	// Create the rasterizer state from the description we just filled out.
	result = components.device->CreateRasterizerState(&rasterDesc, &(components.rasterState));
	if (FAILED(result))
	{
		TRM::Output::debug("Rasterizer State creation failed");
		return false;
	}

	// Now set the rasterizer state.
	components.context->RSSetState(components.rasterState);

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
	components.device->CreateBlendState(&BlendState, &(components.blendState));
	if (FAILED(result))
	{
		TRM::Output::debug("Blend state creation failed");
		return false;
	}

	//Set the blend state
	float bf[4] = { 0, 0, 0, 0 };
	UINT sampleMask = 0xffffffff;
	components.context->OMSetBlendState(components.blendState, bf, sampleMask);


	// Setup the viewport for rendering.
	D3D11_VIEWPORT viewport;
	viewport.Width = (float)config.width;
	viewport.Height = (float)config.height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;

	// Create the viewport.
	components.context->RSSetViewports(1, &viewport);

	CreateMatrices();

	initialized = true;

	return true;
}

bool D3D_Engine::ResizeSwapChain(int width, int height)
{
	//https://msdn.microsoft.com/en-us/library/windows/desktop/bb205075%28v=vs.85%29.aspx#Handling_Window_Resizing

	//SetConigWidthHeightFromWindowHandle(); //don't need to do this now that this class manages its own control
	config.width = width;
	config.height = height;

	//Recreate transform matrices
	CreateMatrices();

	//Resize swap chain buffers
	HRESULT result;

	components.renderTargetView->Release(); //Have to release resources that reference the swap chain buffer
	result = components.swapChain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0); //Setting width and height (2nd and 3rd args respectively) to 0 automatically sets it to the width and height of the client window
	if (FAILED(result))
	{
		TRM::Output::debug("Couldn't resize swapchain buffers.");
		return false;
	}

	// Get buffer and create a render-target-view.
	ID3D11Texture2D* pBuffer;
	result = components.swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBuffer);
	if (FAILED(result))
	{
		TRM::Output::debug("Couldn't get the swapchain buffer.");
		return false;
	}

	result = components.device->CreateRenderTargetView(pBuffer, NULL, &(components.renderTargetView));
	if (FAILED(result))
	{
		TRM::Output::debug("Couldn't create rendertargetview.");
		return false;
	}

	pBuffer->Release();

	components.context->OMSetRenderTargets(1, &(components.renderTargetView), NULL);

	// Set up the viewport.
	D3D11_VIEWPORT vp;
	vp.Width = config.width;
	vp.Height = config.height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	components.context->RSSetViewports(1, &vp);
}

bool D3D_Engine::Engine_Enabled()
{
	return initialized;
}

void D3D_Engine::LockEngine()
{
	render_mutex.lock();
}

void D3D_Engine::UnlockEngine()
{
	render_mutex.unlock();
}

bool D3D_Engine::BeginScene(XMFLOAT4 background_color)
{
	if (!initialized)
	{
		return false;
	}

	// Clear the back buffer.
	components.context->ClearRenderTargetView(components.renderTargetView, (float*)&background_color);

	// Clear the depth buffer.
	components.context->ClearDepthStencilView(components.depthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

	return true;
}

bool D3D_Engine::EndScene()
{
	//No need to check whether engine is enabled. That should have been done with BeginScene call.

	HRESULT res;

	// Present the back buffer to the screen since rendering is complete.
	if (config.vsync_enabled)
	{
		// Lock to screen refresh rate.
		res = components.swapChain->Present(1, 0);
	}
	else
	{
		// Present as fast as possible.
		res = components.swapChain->Present(0, 0);
	}

	if (FAILED(res))
	{
		TRM::Output::debug("swapChain presentation failed.");
		return false;
	}

	return true;
}

ID3D11Device * D3D_Engine::GetDevice()
{
	return components.device;
}

ID3D11DeviceContext * D3D_Engine::GetDeviceContext()
{
	return components.context;
}

bool D3D_Engine::CreateMatrices()
{
	// Setup the fovprojection_to_viewport matrix.
	float fieldOfView = XM_PI / 4.0f;
	float screenAspect = (float)config.width / (float)config.height;

	Projection_Matrices matrices;

	// Create the fovprojection_to_viewport matrix for 3D rendering.
	matrices.fovprojection_to_viewport = XMMatrixTranspose(XMMatrixPerspectiveFovRH(fieldOfView, screenAspect, config.screenNear, config.screenDepth));

	// Create an orthographic fovprojection_to_viewport matrix for 2D rendering.
	matrices.window_to_viewport = XMMatrixTranspose(XMMatrixOrthographicRH((float)config.width, (float)config.height, config.screenNear, config.screenDepth));


	D3D11_BUFFER_DESC matrices_description;
	ZeroMemory(&matrices_description, sizeof(matrices_description));
	matrices_description.ByteWidth = sizeof(matrices);
	matrices_description.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	matrices_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
	matrices_description.MiscFlags = 0;
	matrices_description.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA matrices_data;
	matrices_data.pSysMem = (const void*)(&matrices);
	matrices_data.SysMemPitch = 0;
	matrices_data.SysMemSlicePitch = 0;

	ID3D11Buffer** buffer_matrices_pp = &(buffer_matrices);

	//TRM::Output::console("Creating buffers.");

	HRESULT result;

	result = components.device->CreateBuffer(
		&matrices_description,
		&matrices_data,
		buffer_matrices_pp
	);
	if (FAILED(result))
	{
		TRM::Output::debug("Projection matrix buffer creation failed.");
		return false;
	}

	return true;
}

ID3D11Buffer * D3D_Engine::GetProjectionMatricesBuffer()
{
	return buffer_matrices;
}

void D3D_Engine::GetVideoCardInfo(char* cardName, int& memory)
{
	strcpy_s(cardName, 128, config.videoCardDescription);
	memory = config.videoCardMemory;
	return;
}

D3D_Engine::D3D_Engine_Configuration D3D_Engine::GetConfiguration()
{
	return config;
}
