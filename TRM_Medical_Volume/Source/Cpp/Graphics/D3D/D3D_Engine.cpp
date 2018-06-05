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
	if (m_swapChain)
	{
		m_swapChain->SetFullscreenState(false, NULL);
	}

	if (m_rasterState)
	{
		m_rasterState->Release();
		m_rasterState = nullptr;
	}

	if (m_depthStencilView)
	{
		m_depthStencilView->Release();
		m_depthStencilView = nullptr;
	}

	if (m_depthStencilState)
	{
		m_depthStencilState->Release();
		m_depthStencilState = nullptr;
	}

	if (m_depthStencilBuffer)
	{
		m_depthStencilBuffer->Release();
		m_depthStencilBuffer = nullptr;
	}

	if (m_renderTargetView)
	{
		m_renderTargetView->Release();
		m_renderTargetView = nullptr;
	}

	if (m_deviceContext)
	{
		m_deviceContext->Release();
		m_deviceContext = nullptr;
	}

	if (m_device)
	{
		m_device->Release();
		m_device = nullptr;
	}

	if (m_swapChain)
	{
		m_swapChain->Release();
		m_swapChain = nullptr;
	}
}

D3D_Engine::D3D_Engine()
{
}

D3D_Engine::~D3D_Engine()
{
	initialized = false;
}

bool D3D_Engine::Initialize_Components()
{
	HRESULT result;

	// Create a DirectX graphics interface factory.
	IDXGIFactory* factory;
	result = CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&factory);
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
	config.m_videoCardMemory = (int)(adapterDesc.DedicatedVideoMemory / 1024 / 1024);
	unsigned long long stringLength;
	int error;
	// Convert the name of the video card to a character array and store it.
	//error = wcstombs_s(&stringLength, m_videoCardDescription, 128, adapterDesc.Description, 128);
	error = wcstombs_s((size_t*)&stringLength, config.m_videoCardDescription, adapterDesc.Description, (size_t)128);
	if (error != 0)
	{
		return false;
	}
	TRM::Output::debug("Video card description: ");
	TRM::Output::debug(config.m_videoCardDescription);

	// Release the adapter output.
	adapterOutput->Release();
	adapterOutput = nullptr;

	// Release the adapter.
	adapter->Release();
	adapter = nullptr;

	// Release the factory.
	factory->Release();
	factory = nullptr;

	// Initialize_Components the swap chain description.
	DXGI_SWAP_CHAIN_DESC swapChainDesc;
	ZeroMemory(&swapChainDesc, sizeof(swapChainDesc));

	// Set to a single back buffer.
	swapChainDesc.BufferCount = 1;

	// Set the width and height of the back buffer.
	swapChainDesc.BufferDesc.Width = config.width;
	swapChainDesc.BufferDesc.Height = config.width;

	// Set regular 32-bit surface for the back buffer.
	swapChainDesc.BufferDesc.Format = desiredmode;

	// Set the refresh rate of the back buffer.
	if (config.m_vsync_enabled)
	{
		swapChainDesc.BufferDesc.RefreshRate.Numerator = frame_rate_numerator;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = frame_rate_denominator;
	}
	else
	{
		swapChainDesc.BufferDesc.RefreshRate.Numerator = 0;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
	}

	// Set the usage of the back buffer.
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;

	// Set the handle for the window to render to.
	swapChainDesc.OutputWindow = config.window_handle;

	// Turn multisampling off.
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;

	// Set to full screen or windowed mode.
	if (config.fullscreen)
	{
		swapChainDesc.Windowed = false;
	}
	else
	{
		swapChainDesc.Windowed = true;
	}

	// Set the scan line ordering and scaling to unspecified.
	swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;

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

	// Create the swap chain, Direct3D device, and Direct3D device context.
	result = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, FeatureLevels, ARRAYSIZE(FeatureLevels),
		D3D11_SDK_VERSION, &swapChainDesc, &(components.m_swapChain), &(components.m_device), &MaxSupportedFeatureLevel, &(components.m_deviceContext));
	if (FAILED(result))
	{
		TRM::Output::debug("Device and swap chain creation failed");
		return false;
	}

	TRM::Output::debug("Feature level is " + m.at(components.m_device->GetFeatureLevel()));
	TRM::Output::debug("Max feature level is " + m.at(MaxSupportedFeatureLevel));

	/*
	for (int d = 0; d <= DXGI_FORMAT_YUY2; d++)
	{
	UINT r;
	result=m_device->CheckFormatSupport((DXGI_FORMAT)d, &r);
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
	result = components.m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&backBufferPtr);
	if (FAILED(result))
	{
		TRM::Output::debug("Swapchain getbuffer failed");
		return false;
	}

	// Create the render target view with the back buffer pointer.
	result = components.m_device->CreateRenderTargetView(backBufferPtr, NULL, &(components.m_renderTargetView));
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
	result = components.m_device->CreateTexture2D(&depthBufferDesc, NULL, &(components.m_depthStencilBuffer));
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
	result = components.m_device->CreateDepthStencilState(&depthStencilDesc, &(components.m_depthStencilState));
	if (FAILED(result))
	{
		TRM::Output::debug("Depth Stencil State creation failed");
		return false;
	}

	// Set the depth stencil state.
	components.m_deviceContext->OMSetDepthStencilState(components.m_depthStencilState, 1);

	// Initialize_Components the depth stencil view.
	D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc;
	ZeroMemory(&depthStencilViewDesc, sizeof(depthStencilViewDesc));

	// Set up the depth stencil view description.
	depthStencilViewDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depthStencilViewDesc.Texture2D.MipSlice = 0;

	// Create the depth stencil view.
	result = components.m_device->CreateDepthStencilView(components.m_depthStencilBuffer, &depthStencilViewDesc, &(components.m_depthStencilView));
	if (FAILED(result))
	{
		TRM::Output::debug("Depth stencil view creation failed");
		return false;
	}

	// Bind the render target view and depth stencil buffer to the output render pipeline.
	components.m_deviceContext->OMSetRenderTargets(1, &(components.m_renderTargetView), components.m_depthStencilView);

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
	result = components.m_device->CreateRasterizerState(&rasterDesc, &(components.m_rasterState));
	if (FAILED(result))
	{
		TRM::Output::debug("Rasterizer State creation failed");
		return false;
	}

	// Now set the rasterizer state.
	components.m_deviceContext->RSSetState(components.m_rasterState);

	// Setup the viewport for rendering.
	D3D11_VIEWPORT viewport;
	viewport.Width = (float)config.width;
	viewport.Height = (float)config.height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;

	// Create the viewport.
	components.m_deviceContext->RSSetViewports(1, &viewport);

	initialized = true;
	return true;
}

bool D3D_Engine::Initialized()
{
	return initialized;
}

void D3D_Engine::Resize()
{
	TRM::Output::debug("Resize called but doesn't work yet.");
}

void D3D_Engine::BeginScene(XMFLOAT4 background_color)
{
	if (!initialized)
	{
		return;
	}

	// Clear the back buffer.
	components.m_deviceContext->ClearRenderTargetView(components.m_renderTargetView, (float*)&background_color);

	// Clear the depth buffer.
	components.m_deviceContext->ClearDepthStencilView(components.m_depthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);

	return;
}

void D3D_Engine::EndScene()
{
	if (!initialized)
	{
		return;
	}

	// Present the back buffer to the screen since rendering is complete.
	if (config.m_vsync_enabled)
	{
		// Lock to screen refresh rate.
		components.m_swapChain->Present(1, 0);
	}
	else
	{
		// Present as fast as possible.
		components.m_swapChain->Present(0, 0);
	}

	return;
}

ID3D11Device * D3D_Engine::GetDevice()
{
	return components.m_device;
}

ID3D11DeviceContext * D3D_Engine::GetDeviceContext()
{
	return components.m_deviceContext;
}

XMMATRIX* D3D_Engine::GetProjectionMatrix()
{
	return &(m_projectionMatrix);
}

XMMATRIX* D3D_Engine::GetWorldMatrix()
{
	return &(m_worldMatrix);
}

XMMATRIX* D3D_Engine::GetOrthoMatrix()
{
	return &(m_orthoMatrix);
}

void D3D_Engine::GetVideoCardInfo(char* cardName, int& memory)
{
	strcpy_s(cardName, 128, config.m_videoCardDescription);
	memory = config.m_videoCardMemory;
	return;
}
