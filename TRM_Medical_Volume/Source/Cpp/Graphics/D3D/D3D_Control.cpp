#include "D3D_Control.h"

D3D_Control::D3D_Control()
{
}

D3D_Control::~D3D_Control()
{
}

bool D3D_Control::Initialize(HWND main_window, WindowControls* parent, WindowObject::WindowObject_Params initial_parameters)
{
	if (!main_window)
	{
		TRM::Output::debug("Main window handle is nullptr.");
		return false;
	}

	Control::Control_Params c_params;
	c_params.parent_handle = main_window;

	//Static control
	{
		c_params.class_name = L"STATIC";
		c_params.window_name = L"";
		c_params.style = WS_CHILD | SS_NOTIFY | SS_OWNERDRAW | SS_SUNKEN;
		
		if (!Control::Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), parent, c_params, initial_parameters))
		{
			return false;
		}
		//SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	config.window_handle = Control::Handle(); //set the configuration window handle to the static window handle that has been created

	if (!SetWindowSubclass(Control::Handle(),
		&(D3D_Control::MyWndProc),
		uIdSubclass,
		(DWORD_PTR)this))
	{
		TRM::Output::debug("Couldn't set window subclass.");
		return false;
	}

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

bool D3D_Control::SetConigWidthHeightFromWindowHandle()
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

bool D3D_Control::Resize(int left, int top, int width, int height)
{	
	//https://msdn.microsoft.com/en-us/library/windows/desktop/bb205075%28v=vs.85%29.aspx#Handling_Window_Resizing

	initialized = false;

	//SetConigWidthHeightFromWindowHandle(); //don't need to do this now that this class manages its own control
	config.width = width;
	config.height = height;

	//Resize the control
	//This approach can "dock" an object
	SetWindowPos(
		Control::Handle(),
		NULL, //No insert after preference
		left,
		top,
		width,
		height,
		SWP_SHOWWINDOW
	);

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

	initialized = true;
}

void D3D_Control::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	UINT message = 0;
	switch (message)
	{
	case WM_LBUTTONDOWN:
		TRM::Output::debug("Static control left button down.");
		break;
	case WM_LBUTTONUP:
		TRM::Output::debug("Static control left button up.");
		break;
	default:
		TRM::Output::debug("Unanticipated message " + TRM::Strings::tostring(message));
	}

	int xPos = GET_X_LPARAM(lParam);
	int yPos = GET_Y_LPARAM(lParam);
	TRM::Output::debug("Mouse position in static window " + TRM::Strings::tostring(xPos) + "x" + TRM::Strings::tostring(yPos));
}

LRESULT D3D_Control::MyWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
	D3D_Control* passed_this = (D3D_Control*)dwRefData; //Pointer to the object instance passed to this function here.

	switch (msg)
	{
	case WM_PAINT:
		break;
	default:
		break;
	}
	TRM::Output::debug("Subclass process called.");
	return DefSubclassProc(hWnd, msg, wParam, lParam);
}
