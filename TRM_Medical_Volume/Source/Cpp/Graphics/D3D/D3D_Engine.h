#pragma once

#include <d3d11_1.h>
#include <DXGI.h>
#include <directxmath.h>
#include "..\..\Common\TRM.h"
#include <map>
#include <mutex>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;

class D3D_Engine
{
public:
	struct D3D_Engine_Configuration
	{
		HWND window_handle;
		int width = 1;
		int height = 1;
		float screenDepth = 10000.0f;
		float screenNear = FLT_MIN;
		bool fullscreen = false; //This should probably always be falw for a window.
		bool vsync_enabled = false; //This should probably always be false for a window.
		int videoCardMemory;
		char videoCardDescription[128];
	};

	class D3D_Engine_Components
	{
	public:
		D3D_Engine_Components();
		~D3D_Engine_Components();

		IDXGISwapChain1* swapChain = nullptr;
		ID3D11Device* device = nullptr;
		ID3D11DeviceContext* context = nullptr;
		ID3D11RenderTargetView* renderTargetView = nullptr;
		ID3D11Texture2D* depthStencilBuffer = nullptr;
		ID3D11DepthStencilState* depthStencilState = nullptr;
		ID3D11DepthStencilView* depthStencilView = nullptr;
		ID3D11RasterizerState* rasterState = nullptr;
		ID3D11BlendState* blendState = nullptr;

		void ReleaseResources();
	};

	struct Projection_Matrices
	{
		XMMATRIX fovprojection_to_viewport; //This is a scaled perspective projection
		XMMATRIX window_to_viewport; //This is an orthographic projection that converts window space to viewport space
	};
	static_assert((sizeof(Projection_Matrices) % 16) == 0, "Constant Buffer size must be 16-byte aligned");

public:
	D3D_Engine();
	~D3D_Engine();

	void ReleaseResources();

	bool Initialize_Components(D3D_Engine_Configuration config);
	bool ResizeSwapChain(int width, int height);
	
	bool Engine_Enabled();
	void LockEngine();
	void UnlockEngine();

	bool BeginScene(XMFLOAT4 background_color);
	bool EndScene();

	ID3D11Device* GetDevice();
	ID3D11DeviceContext* GetDeviceContext();

	ID3D11Buffer* GetProjectionMatricesBuffer();

	void GetVideoCardInfo(char*, int&);

	D3D_Engine_Configuration GetConfiguration();

private:
	bool CreateMatrices();
	D3D_Engine_Configuration config;
	D3D_Engine_Components components;

	ID3D11Buffer* buffer_matrices=nullptr;

	std::mutex render_mutex;
	bool initialized = false;
};