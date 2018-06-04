#include "D3D_Window.h"

D3D_Window::D3D_Window()
{
}

D3D_Window::~D3D_Window()
{
	D3D_Engine::~D3D_Engine();
}

bool D3D_Window::Initialize(HWND hwnd)
{
	if (!hwnd)
	{
		TRM::Output::debug("Window handle is nullptr.");
		return false;
	}

	config.window_handle = hwnd;

	int result;
	
	//Get the current window size.
	LPRECT window_size;
	result = GetWindowRect(hwnd, window_size);

	if (result == 0)
	{
		TRM::Output::debug("Couldn't get window size.");
		return false;
	}

	config.width = window_size->right-window_size->left; //the "right" is the next rightward pixel outside the window, "left" is the first inside
	config.height = window_size->bottom - window_size->top; //the bottom is the next lower pixel outside the window, top is the first inside

	config.screenDepth = 10000.0f;
	config.screenNear = 0.1f;
	config.fullscreen = false; //This should probably always be falw for a window.
	config.m_vsync_enabled = false; //This should probably always be false for a window.
	config.m_videoCardMemory;
	config.m_videoCardDescription[128];

	// Setup the projection matrix.
	float fieldOfView, screenAspect;
	fieldOfView = 3.141592654f / 4.0f;
	screenAspect = (float)config.width / (float)config.height;

	// Create the projection matrix for 3D rendering.
	m_projectionMatrix = XMMatrixPerspectiveFovLH(fieldOfView, screenAspect, config.screenNear, config.screenDepth);

	// Initialize_Components the world matrix to the identity matrix.
	m_worldMatrix = XMMatrixIdentity();

	// Create an orthographic projection matrix for 2D rendering.
	m_orthoMatrix = XMMatrixOrthographicLH((float)config.width, (float)config.height, config.screenNear, config.screenDepth);

	return D3D_Engine::Initialize_Components();
}

void D3D_Window::Resize()
{
	TRM::Output::debug("Resize function called but doesn't do anything yet.");
	D3D_Engine::Resize();
}
