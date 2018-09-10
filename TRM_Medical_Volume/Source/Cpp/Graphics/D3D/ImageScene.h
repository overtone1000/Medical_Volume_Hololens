#pragma once

#include "DirectXMath.h"

#include "..\Graphics\D3D\D3D_Control.h"

#include "..\Graphics\Common\ShaderSet.h"
#include "..\Graphics\Common\Mesh.h"
#include "..\Graphics\Common\Spaces.h"

#include "..\Common\TRM.h"
#include "..\Win32\TRM_Win32.h"
#include "..\Graphics\D3D\TRM_D3D.h"
#include "..\Graphics\Common\ShaderCommons.h"

#include "D3D_Primitives.h"
#include "D3D_RenderableCollection.h"

using namespace DirectX;

class ImageScene : public D3D_Control
{
public: 
	ImageScene();
	~ImageScene();

	void ReleaseResources();

	bool Initialize(HWND main_window, HMENU id, WindowObject::WindowObject_Params initial_parameters);

	void Update();

	void RenderFrame();

	void Window_Resized(int left, int top, int width, int height);
	void Image_Resized(int width, int height);

	int ImageWidth();
	int ImageHeight();
	DXGI_FORMAT GetTextureFormat();
	int WindowWidth();
	int WindowHeight();

	void SetDefaultTextureResourceView();
	
	void SetPositionSizeInWindow(XMFLOAT2 position, XMFLOAT2 size);

	void SetTextureResourceview(ID3D11ShaderResourceView ** new_resourceview, int image_width, int image_height);

protected:
	Spatial::SpatialTransform image_to_window; //this is really for processing user input. Resulting pixel coordinates could be converted to image coordinates.
	Spatial::ParentSpace image_to_viewport; //this one is really for the shader. Send image coordinates in the vertex buffer.
	void CalculateMatrices();

	std::thread render_thread;
	bool continue_rendering = true;
	bool render_frame = false;
	void Render();

	ShaderSet color_shader;
	ShaderSet texture_shader;

	Mesh<ShaderCommons::InputLayouts::Pos3Col4::Vertex> tri_mesh;

	Mesh<ShaderCommons::InputLayouts::Pos3Tex2::Vertex> texture_mesh;

	ID3D11SamplerState* sampler = nullptr;

	ID3D11Texture2D * texture_screensave = nullptr;
	ID3D11ShaderResourceView * texture_screensave_resourceview = nullptr;

	ID3D11ShaderResourceView ** texture_current_resourceview = nullptr;

	bool UpdateMeshes();

	//Resizing
	//bool update_matrices_flag = true; //initialize to true so that dummy buffers are made before the first render call
	//bool update_mesh_flag = true; //initialize to true so dummy buffers are made before first render call
	//bool resize_control_flag = false;
	int port_left = 0;
	int port_top = 0;
	int port_width = 1;
	int port_height = 1;

	XMFLOAT2 fractional_position_in_window = XMFLOAT2(0, 0);
	XMFLOAT2 fractional_size_in_window = XMFLOAT2(1, 1);

	//These are temporary and should later be replaced.
	int image_width=400;
	int image_height=200;

protected:
	LRESULT ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	D3D_RenderableCollection children;
};


