#pragma once

#include "ImageScene.h"
#include <numeric>

#include <opencv2/core.hpp>

using namespace DirectX;

class cvMatScene : public ImageScene
{
private:
	cv::Mat mat;

	D3D11_MAPPED_SUBRESOURCE mapped;
	ID3D11Texture2D * texture = nullptr;
	ID3D11ShaderResourceView * texture_resourceview = nullptr;

public:
	cvMatScene();
	~cvMatScene();
	bool Initialize(HWND main_window, HMENU id, WindowObject::WindowObject_Params initial_parameters);

	void UpdateTexture();
	void ResizeTexture(unsigned int width, unsigned int height, DXGI_FORMAT format);
protected:
	LRESULT ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

public:
	class WMHandler
	{
	public:
		virtual LRESULT ProcessChildMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) = 0;
	};

protected:
	enum InteractionMode
	{
		None,
		PlacingCircularROI,
		SendWM_To_Handler
	};
	InteractionMode imode = None;
	WMHandler* handler=nullptr;
public:
	cv::Mat* GetMat();

	void PlaceCircularROI();
	void SendMessagesToHandler(WMHandler* handler);
protected:
	void MarkRegion();
	
	D3D_Primitives::Circle* circ=nullptr;
};