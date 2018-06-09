#include "D3D_Window.h"

D3D_Window::D3D_Window()
{
}

D3D_Window::~D3D_Window()
{
}

bool D3D_Window::Initialize(HWND hwnd)
{
	if (!hwnd)
	{
		TRM::Output::debug("Window handle is nullptr.");
		return false;
	}

	config.window_handle = hwnd;

	if (!SetConigWidthHeightFromWindowHandle())
	{
		return false;
	}
	
	config.screenDepth = 10000.0f;
	config.screenNear = FLT_MIN;
	config.fullscreen = true; //This should probably always be falw for a window.
	config.vsync_enabled = false; //This should probably always be false for a window.

	return D3D_Engine::Initialize_Components();
}

bool D3D_Window::SetConigWidthHeightFromWindowHandle()
{
	int result;

	//Get the current window size.
	RECT window_size;
	result = GetWindowRect(config.window_handle, &window_size);

	if (result == 0)
	{
		TRM::Output::debug("Couldn't get window size.");
		return false;
	}

	config.width = window_size.right - window_size.left; //the "right" is the next rightward pixel outside the window, "left" is the first inside
	config.height = window_size.bottom - window_size.top; //the bottom is the next lower pixel outside the window, top is the first inside

	if (config.width <= 0) { config.width = 1; }
	if (config.height <= 0) { config.height = 1; }

	TRM::Output::debug("D3DWindow size is now " + TRM::Strings::tostring(config.width) + "x" + TRM::Strings::tostring(config.height));
	
	return true;
}

bool D3D_Window::Resize()
{	
	//https://msdn.microsoft.com/en-us/library/windows/desktop/bb205075%28v=vs.85%29.aspx#Handling_Window_Resizing

	initialized = false;

	SetConigWidthHeightFromWindowHandle();
	CreateMatrices();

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

	initialized = true;
}
