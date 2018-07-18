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
		
		if (!Control::Create((HINSTANCE)GetWindowLongPtr(main_window, GWLP_HINSTANCE), parent, c_params, initial_parameters))
		{
			return false;
		}
		//SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	D3D_Engine::D3D_Engine_Configuration config;

	config.window_handle = Control::Handle(); //set the configuration window handle to the static window handle that has been created

	if (!SetWindowSubclass(Control::Handle(),
		&(D3D_Control::MyWndProc),
		uIdSubclass,
		(DWORD_PTR)this))
	{
		TRM::Output::debug("Couldn't set window subclass.");
		return false;
	}
	
	config.screenDepth = 10000.0f;
	config.screenNear = FLT_MIN;
	config.fullscreen = true; //This should probably always be falw for a window.
	config.vsync_enabled = false; //This should probably always be false for a window.

	return D3D_Engine::Initialize_Components(config);
}

bool D3D_Control::SetConigWidthHeightFromWindowHandle()
{
	int result;

	//Get the current window size.
	RECT window_size;
	result = GetWindowRect(D3D_Engine::GetConfiguration().window_handle, &window_size);

    if (result == 0)
	{
		TRM::Output::debug("Couldn't get window size.");
		return false;
	}

	int newwidth = window_size.right - window_size.left; //the "right" is the next rightward pixel outside the window, "left" is the first inside
	int newheight = window_size.bottom - window_size.top; //the bottom is the next lower pixel outside the window, top is the first inside

	if (newwidth <= 0) { newwidth = 1; }
	if (newheight <= 0) { newheight = 1; }

	Resize(window_size.left, window_size.top, newwidth, newheight);

	TRM::Output::debug("D3DWindow size is now " + TRM::Strings::tostring(newwidth) + "x" + TRM::Strings::tostring(newheight));
	
	return true;
}

bool D3D_Control::Resize(int left, int top, int width, int height)
{	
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

	bool retval = ResizeSwapChain(width, height); //This will re-enabled the engine

	return retval;
}

bool D3D_Control::Handle_WM(UINT message, WPARAM wParam, LPARAM lParam)
{
	return false;
}

LRESULT D3D_Control::MyWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
	D3D_Control* passed_this = (D3D_Control*)dwRefData; //Pointer to the object instance passed to this function here.

	return passed_this->ProcessWindowsMessage(hWnd, msg, wParam, lParam);
}

LRESULT D3D_Control::ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{

	TRM::Output::debug("Windows message processing function not overloaded.");

	return DefSubclassProc(hWnd, msg, wParam, lParam);
}
