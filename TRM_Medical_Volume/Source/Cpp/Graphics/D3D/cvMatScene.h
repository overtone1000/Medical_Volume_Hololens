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

	void Window_Resized(int left, int top, int width, int height);
	void Image_Resized(int width, int height);

	void UpdateTexture();
	void ResizeTexture(unsigned int width, unsigned int height, DXGI_FORMAT format);
protected:
	LRESULT ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
public:
	cv::Mat* GetMat();
protected:
	void MarkRegion();
	
	D3D_Primitives::Circle* circ=nullptr;
};