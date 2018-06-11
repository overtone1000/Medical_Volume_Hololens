#include "graphics_manager.h"

graphics_manager::graphics_manager()
{
	m_Direct3D = 0;
	m_Camera = 0;
	m_medvol = 0;
}


graphics_manager::graphics_manager(const graphics_manager& other)
{
}


graphics_manager::~graphics_manager()
{
}


bool graphics_manager::Initialize(int screenWidth, int screenHeight, HWND hwnd)
{
	bool result;

	// Create the Direct3D object.
	m_Direct3D = new D3DClass();
	if (!m_Direct3D)
	{
		return false;
	}

	// Initialize_Components the Direct3D object.
	result = m_Direct3D->Initialize(screenWidth, screenHeight, VSYNC_ENABLED, hwnd, FULL_SCREEN, SCREEN_DEPTH, SCREEN_NEAR);
	if (!result)
	{
		MessageBox(hwnd, L"Could not initialize Direct3D", L"Error", MB_OK);
		return false;
	}

	// Create the camera object.
	m_Camera = new CameraClass;
	if (!m_Camera)
	{
		return false;
	}

	// Create the model object.
	m_medvol = new Medical_Volume();
	if (!m_medvol)
	{
		return false;
	}

	// Initialize_Components the model object.
	TRM_utils::currentdirectory();
	//result = m_Model->Initialize_Components(m_Direct3D->GetDevice(), m_Direct3D->GetDeviceContext(), "C:\\Users\\Tyler Moore\\Desktop\\TestDICOM_CT\\00002348"); // "..\\DICOM_Renderer\\stone01.tga");
	//result = m_medvol->Initialize_Components(m_Direct3D->GetDevice(), m_Direct3D->GetDeviceContext(), "C:\\Users\\Tyler Moore\\Desktop\\TestDICOM_CT\\wholeseries\\00000024");// ..\\DICOM_Renderer\\stone01.tga");
	char* filename = "C:\Users\Tyler Moore\Desktop\TestDICOM_CT\CT1_partial\\consolidated.vol";
	result = m_medvol->Initialize(m_Direct3D->GetDevice(), m_Direct3D->GetDeviceContext(), hwnd, filename);

	if (!result)
	{
		MessageBox(hwnd, L"Could not initialize the model object.", L"Error", MB_OK);
		return false;
	}
	
	return true;
}


void graphics_manager::Shutdown()
{
	
	// Release the model object.
	if (m_medvol)
	{
		m_medvol->ReleaseResources();
		delete m_medvol;
		m_medvol = 0;
	}

	// Release the camera object.
	if (m_Camera)
	{
		delete m_Camera;
		m_Camera = 0;
	}

	// Release the Direct3D object.
	if (m_Direct3D)
	{
		m_Direct3D->Shutdown();
		delete m_Direct3D;
		m_Direct3D = 0;
	}

	return;
}


bool graphics_manager::Frame()
{
	bool result;
	int thismillis = TRM_utils::millis();
	float interval = (float)(thismillis - lastmillis);
	if (lastmillis == 0) { interval = 0.0; }
	lastmillis = thismillis;
	
	pitch += interval*(6.28 / 40.0 / 1000.0);
	//pitch = 0;
	//pitch = -6.28 / 8;
	yaw += interval*(6.28 / 20.0 / 1000.0);
	//yaw = 0;
	//yaw = 6.28 / 8;	
	//roll += interval*(6.28 / 10.0 / 1000.0);
	//roll = 0

	m_medvol->UpdateSliceBuffersDemo(m_Direct3D->GetDevice());
	
	m_Camera->SetView(1000.0f, m_medvol->Modelspace_VolumeCenter(), pitch, yaw, roll);
	//m_Camera->SetView(1000.0f, XMFLOAT3(0.0,0.0,0.0), pitch, yaw, roll);

	//Something is probably wrong with the Texturespace_To_Realspace function
	//Try rendering the ol' frame around the volume...

	// Render the graphics scene.
	result = Render();
	if (!result)
	{
		return false;
	}
	return true;
}

bool graphics_manager::Render()
{
	XMMATRIX worldMatrix, viewMatrix, projectionMatrix;
	bool result;

	// Clear the buffers to begin the scene.
	m_Direct3D->BeginScene(0.0f, 0.0f, 0.0f, 1.0f);

	// Get the world, view, and fovprojection_to_viewport matrices from the camera and d3d objects.
	m_Direct3D->GetWorldMatrix(worldMatrix);
	m_Camera->GetViewMatrix(viewMatrix);
	m_Direct3D->GetProjectionMatrix(projectionMatrix);

	m_medvol->Render(m_Direct3D->GetDeviceContext(), worldMatrix, viewMatrix, projectionMatrix);

	// Present the rendered scene to the screen.
	m_Direct3D->EndScene();
	return true;
}
