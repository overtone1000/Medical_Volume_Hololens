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
	void UpdateTexture();
	void ResizeTexture(unsigned int width, unsigned int height, DXGI_FORMAT format);
protected:
	LRESULT ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
public:
	cv::Mat* GetMat();
protected:
	void MarkRegion();
	
};