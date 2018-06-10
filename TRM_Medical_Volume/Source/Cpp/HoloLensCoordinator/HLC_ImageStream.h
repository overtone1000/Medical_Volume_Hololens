#pragma once

#include "DirectXMath.h"
#include "..\Graphics\Common\ShaderSet.h"
#include "..\Graphics\Common\Mesh.h"

#include "..\Win32\TRM_Win32.h"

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

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};

	Mesh<VertexType_col> tri_mesh;

public:
	struct Image_Matrices
	{
		XMMATRIX image_to_window;
		XMMATRIX window_to_image;
	};
	static_assert((sizeof(Image_Matrices) % 16) == 0, "Constant Buffer size must be 16-byte aligned");
	ID3D11Buffer* GetMatrices();
private:
	ID3D11Buffer* matrices_buffer = nullptr;
	Image_Matrices matrices_for_D3D;
	Image_Matrices matrices_for_HLSL;
	bool CalculateMatrices();

	//Resizing
	bool image_resized_flag = true; //initialize to true so that dummy buffers are made before the first render call
	bool window_resized_flag = true; //initialize to true so dummy buffers are made before first render call
	int window_width = 1;
	int window_height = 1;
	//These are temporary and should later be replaced.
	int image_width=200;
	int image_height=400;
};