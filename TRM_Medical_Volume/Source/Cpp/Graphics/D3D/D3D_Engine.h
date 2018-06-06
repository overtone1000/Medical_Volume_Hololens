#pragma once

#include <d3d11.h>
#include <DXGI.h>
#include <directxmath.h>
#include "..\..\Common\TRM.h"
#include <map>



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
		float screenNear = 0.1f;
		bool fullscreen = false; //This should probably always be falw for a window.
		bool m_vsync_enabled = false; //This should probably always be false for a window.
		int m_videoCardMemory;
		char m_videoCardDescription[128];
	};

	class D3D_Engine_Components
	{
	public:
		D3D_Engine_Components();
		~D3D_Engine_Components();

		IDXGISwapChain* m_swapChain = nullptr;
		ID3D11Device* m_device = nullptr;
		ID3D11DeviceContext* m_deviceContext = nullptr;
		ID3D11RenderTargetView* m_renderTargetView = nullptr;
		ID3D11Texture2D* m_depthStencilBuffer = nullptr;
		ID3D11DepthStencilState* m_depthStencilState = nullptr;
		ID3D11DepthStencilView* m_depthStencilView = nullptr;
		ID3D11RasterizerState* m_rasterState = nullptr;

		void ReleaseResources();
	};

public:
	D3D_Engine();
	~D3D_Engine();

	bool Initialize_Components();
	bool Initialized();
	void Resize();

	void BeginScene(XMFLOAT4 background_color);
	void EndScene();

	ID3D11Device* GetDevice();
	ID3D11DeviceContext* GetDeviceContext();

	XMMATRIX* GetProjectionMatrix();
	XMMATRIX* GetWorldMatrix();
	XMMATRIX* GetOrthoMatrix();

	void GetVideoCardInfo(char*, int&);

protected:
	D3D_Engine_Configuration config;
	D3D_Engine_Components components;

	XMMATRIX m_projectionMatrix = XMMatrixIdentity();
	XMMATRIX m_worldMatrix = XMMatrixIdentity();
	XMMATRIX m_orthoMatrix = XMMatrixIdentity();

private:
	bool initialized = false;
};