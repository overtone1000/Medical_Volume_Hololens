#pragma once

#include "DirectXMath.h"
#include "..\Graphics\Common\ShaderSet.h"
#include "..\Graphics\Common\Mesh.h"

#include "..\Common\TRM.h"
#include "..\Win32\TRM_Win32.h"
#include "..\Graphics\D3D\TRM_D3D.h"

using namespace DirectX;

class HLC_ImageStream
{
public: 
	HLC_ImageStream();
	~HLC_ImageStream();

	void ReleaseResources();

	bool Initialize(ID3D11Device* device);

	void Update(ID3D11Device* device);
	void Render(ID3D11DeviceContext* context, ID3D11Buffer* projection_matrices);
	void Window_Resized(int width, int height);
	void Image_Resized(int width, int height);
private:
	ShaderSet color_shader;
	ShaderSet texture_shader;

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};

	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT2 tex;
	};

	Mesh<VertexType_col> tri_mesh;

	Mesh<VertexType_tex> texture_mesh;

	ID3D11SamplerState* sampler = nullptr;
	ID3D11Texture2D * texture = nullptr;
	ID3D11ShaderResourceView * texture_resourceview = nullptr;

public:
	struct Image_Matrices
	{
		//in this context:
		//image space is 0,0 top left and width,height at bottom right
		//window space is 0,0 top left and width,height at bottom right
		//viewport space is -1,1 at top left and 1,-1 at bottom right
		XMMATRIX image_to_window;
		XMMATRIX image_to_viewport; //this one is really for the shader. Send image coordinates in the vertex buffer.
		XMMATRIX window_to_image; //this is really for processing user input. Resulting pixel coordinates could be converted to image coordinates.
		XMMATRIX viewport_to_image;
	};
	static_assert((sizeof(Image_Matrices) % 16) == 0, "Constant Buffer size must be 16-byte aligned");
	ID3D11Buffer* GetMatrices();
private:
	ID3D11Buffer* matrices_buffer = nullptr;
	Image_Matrices matrices_for_D3D;
	Image_Matrices matrices_for_HLSL;
	bool CalculateMatrices();

	//Resizing
	bool update_matrices_flag = true; //initialize to true so that dummy buffers are made before the first render call
	bool update_mesh_flag = true; //initialize to true so dummy buffers are made before first render call
	int window_width = 1;
	int window_height = 1;
	//These are temporary and should later be replaced.
	int image_width=400;
	int image_height=200;
};