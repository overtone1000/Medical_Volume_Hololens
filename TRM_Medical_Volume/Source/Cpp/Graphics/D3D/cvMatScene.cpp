#include "cvMatScene.h"

cvMatScene::cvMatScene()
{
}

cvMatScene::~cvMatScene()
{
	if (texture)
	{
		texture->Release();
		texture = nullptr;
	}
	if (texture_resourceview)
	{
		texture_resourceview->Release();
		texture_resourceview = nullptr;
	}
	if (circ)
	{
		delete circ;
		circ = nullptr;
	}
}

bool cvMatScene::Initialize(HWND main_window, HMENU id, WindowObject::WindowObject_Params initial_parameters)
{
	if (!ImageScene::Initialize(main_window, id, initial_parameters))
	{
		return false;
	}
	
	circ = new D3D_Primitives::Circle(this->GetDevice());
	children.Add(circ);
	circ->SetUnderlyingTransform(image_to_viewport.GetMatricesForCalculations()->transform);
	
	LockEngine();
	RenderFrame();
	circ->Update(this->GetDevice());
	UnlockEngine();

	return true;
}

void cvMatScene::Window_Resized(int left, int top, int width, int height)
{
	ImageScene::Window_Resized(left, top, width, height);
	circ->SetUnderlyingTransform(image_to_viewport.GetMatricesForCalculations()->transform);

	LockEngine();
	RenderFrame();
	circ->Update(this->GetDevice());
	UnlockEngine();
}

void cvMatScene::Image_Resized(int width, int height)
{
	ImageScene::Image_Resized(width,height);
	circ->SetUnderlyingTransform(image_to_viewport.GetMatricesForCalculations()->transform);

	LockEngine();
	RenderFrame();
	circ->Update(this->GetDevice());
	UnlockEngine();
}

void cvMatScene::UpdateTexture()
{
	//TRM::Output::debug("Updating textures.");
	GetDeviceContext()->Map(texture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	//memcpy(mapped.pData, image_data.data(), image_data.size());
	memcpy(mapped.pData, mat.data, mat.dataend - mat.datastart);
	GetDeviceContext()->Unmap(texture, 0);
}

void cvMatScene::ResizeTexture(unsigned int width, unsigned int height, DXGI_FORMAT format)
{
	TRM::Output::debug("Acquisition started.");

	D3D11_TEXTURE2D_DESC texture_description;
	texture_description.Width = width;
	texture_description.Height = height;
	texture_description.MipLevels = 1;
	texture_description.Format = format;
	texture_description.Usage = D3D11_USAGE_DYNAMIC;
	texture_description.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	texture_description.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	texture_description.MiscFlags = 0; //was 0 in old program
	texture_description.ArraySize = 1;
	texture_description.SampleDesc.Count = 1;
	texture_description.SampleDesc.Quality = 0;

	D3D11_SHADER_RESOURCE_VIEW_DESC srv_description;
	srv_description.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srv_description.Texture3D.MostDetailedMip = 0;
	srv_description.Texture3D.MipLevels = -1;
	srv_description.Format = texture_description.Format;

	mapped.RowPitch = width;
	mapped.DepthPitch = height*width;

	if (texture)
	{
		texture->Release();
		texture = nullptr;
	}

	if (texture_resourceview)
	{
		texture_resourceview->Release();
		texture_resourceview = nullptr;
	}

	int bytes_per_pixel = 4;

	TRM::Output::debug("Creating textures.");

	LockEngine();
	HRESULT res = GetDevice()->CreateTexture2D(&texture_description, nullptr, &texture);
	UnlockEngine();

	if (res != S_OK)
	{
		TRM::Output::debug("Error: Problem with texture 2D creation");
		return;
	}

	if (texture != nullptr)
	{
		LockEngine();
		HRESULT res = GetDevice()->CreateShaderResourceView(texture, &srv_description, &texture_resourceview);
		UnlockEngine();
		if (res != S_OK)
		{
			TRM::Output::debug("Error: Problem with texture 2D resource view creation");
			return;
		}
	}

	SetTextureResourceview(&texture_resourceview, width, height);
	RenderFrame();
}

LRESULT cvMatScene::ProcessWindowsMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_LBUTTONDOWN:
	{
		MarkRegion();
	}
	case WM_LBUTTONUP:
		TRM::Output::debug("Static control left button up.");
		break;
	case WM_MOUSEMOVE:
	{
		int xPos = GET_X_LPARAM(lParam);
		int yPos = GET_Y_LPARAM(lParam);
		TRM::Output::debug("Mouse position in static window " + TRM::Strings::tostring(xPos) + "x" + TRM::Strings::tostring(yPos));

		XMVECTOR window_pos = XMVectorZero();
		window_pos.m128_f32[0] = xPos;
		window_pos.m128_f32[1] = yPos;

		XMVECTOR image_pos = DirectX::XMVector2Transform(window_pos, image_to_window.GetMatricesForCalculations()->inverse);
		TRM::Output::debug("Mouse position in image " + TRM::Strings::tostring(image_pos.m128_f32[0]) + "x" + TRM::Strings::tostring(image_pos.m128_f32[1]));

		circ->SetPosition(XMFLOAT2(image_pos.m128_f32[0], image_pos.m128_f32[1]));
		LockEngine();
		RenderFrame();
		circ->Update(this->GetDevice());
		UnlockEngine();
		break;
	}
	case WM_MOUSEWHEEL:
	{
		unsigned short fwKeys = GET_KEYSTATE_WPARAM(wParam);
		short zDelta = GET_WHEEL_DELTA_WPARAM(wParam); //positive is away from user, negative toward
		float increments = zDelta / WHEEL_DELTA;

		unsigned int coef = 5;

		float current_radius = circ->GetRadius();
		float new_radius = current_radius + increments*coef;

		if (new_radius <= 0)
		{
			new_radius = 1;
		}

		circ->SetRadius(new_radius);
		LockEngine();
		RenderFrame();
		circ->Update(this->GetDevice());
		UnlockEngine();
	}
	case WM_PAINT:
	{
		LockEngine();
		RenderFrame();
		UnlockEngine();
		break;
	}
	default:
		//TRM::Output::debug("Unanticipated message " + TRM::Strings::tostring(msg));
		break;
	}

	return DefSubclassProc(hWnd, msg, wParam, lParam);
}

cv::Mat * cvMatScene::GetMat()
{
	return &mat;
}

void cvMatScene::MarkRegion()
{
	if (mat.empty())
	{
		return;
	}

	int radius = ceil(circ->GetRadius());
	XMFLOAT2 center = circ->GetPosition();

	int left = center.x - radius;
	int right = center.x + radius;
	int top = center.y - radius;
	int bottom = center.y + radius;

	left = TRM::Math::clamp(left, 0, mat.cols - 1);
	right = TRM::Math::clamp(right, 0, mat.cols - 1);
	top = TRM::Math::clamp(top, 0, mat.rows - 1);
	bottom = TRM::Math::clamp(bottom, 0, mat.rows - 1);

	//cv::Rect r(left,top,right-left,bottom-top);
	//cv::Mat roi(mat(r)); //creates a pointer matrix "roi" to the original matrix "mat" defined by rectangle r

	std::vector<cv::Vec4b*> pixels;

	float r_squared = pow(radius, 2);
	for (int x = left; x <= right; x++)
	{
		float x_comp = x - center.x;
		for (int y = top; y <= bottom; y++)
		{
			float y_comp = y - center.y;
			float dist_squared = pow(x_comp, 2) + pow(y_comp, 2);
			if (r_squared >= dist_squared)
			{
				pixels.push_back(&(mat.at<cv::Vec4b>(y, x)));
			}
		}
	}

	if (false)
	{
		cv::Vec4b color = cv::Vec4b(255, 0, 0, 255);
		for (auto it = pixels.begin(); it != pixels.end(); it++)
		{
			**it = color;
		}
	}

	const int dimensions = 3;

	//Calculate the sum of each element
	unsigned long sum[dimensions];
	ZeroMemory(sum, sizeof(sum));
	for (auto it = pixels.begin(); it != pixels.end(); it++)
	{
		for (int n = 0; n < dimensions; n++)
		{
			sum[n] += (*it)->val[n];
		}
	}

	//Calculate the mean of each element
	double mean[dimensions];
	ZeroMemory(mean, sizeof(mean));
	for (int n = 0; n < dimensions; n++)
	{
		mean[n] = (double)sum[n] / (double)pixels.size();
	}

	//Calculate the standard deviation
	double stddev_sum[dimensions];
	ZeroMemory(stddev_sum, sizeof(stddev_sum));
	for (auto it = pixels.begin(); it != pixels.end(); it++)
	{
		for (int n = 0; n < dimensions; n++)
		{
			stddev_sum[n] += pow((float)(**it)[n]-mean[n],2);
		}
	}
	double stddev[4];
	ZeroMemory(stddev, sizeof(stddev));
	for (int n = 0; n < dimensions; n++)
	{
		stddev[n] = pow(stddev_sum[n] / (double)pixels.size(),0.5f);
	}

	TRM::Output::debug("Mean = " + TRM::Strings::tostring(mean[0]) + ", " + TRM::Strings::tostring(mean[1]) + ", " + TRM::Strings::tostring(mean[2]));
	TRM::Output::debug("StdDev = " + TRM::Strings::tostring(stddev[0]) + ", " + TRM::Strings::tostring(stddev[1]) + ", " + TRM::Strings::tostring(stddev[2]));

	UpdateTexture();
	RenderFrame();
}
