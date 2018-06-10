#include "HoloLens_Coordinator_GUI.h"



void HoloLens_Coordinator_GUI::Connect_Button::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Test button clicked.");
}

void HoloLens_Coordinator_GUI::IP_Control::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("IP Control clicked.");
}

void HoloLens_Coordinator_GUI::Static_Control::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Static control clicked.");
}

void HoloLens_Coordinator_GUI::Compression_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Compression control clicked.");
}


bool HoloLens_Coordinator_GUI::Initialize(HWND application_main_window)
{
	this->main_window = application_main_window;


	LOGFONTW font_params;
	ZeroMemory(&font_params, sizeof(font_params));
	font_params.lfHeight = font_height;
	lstrcpyW(font_params.lfFaceName, L"Segoe UI");
	//strcpyW(L"Segoe UI", font_params.lfFaceName);
	default_font = CreateFontIndirect(&font_params);

	if (!default_font)
	{
		TRM::Output::debug("Font creation failed.");
	}

	INITCOMMONCONTROLSEX  ccinit;
	ccinit.dwICC = ICC_INTERNET_CLASSES;
	ccinit.dwSize = sizeof(INITCOMMONCONTROLSEX);
	if (!InitCommonControlsEx(&ccinit)) //Enable the IP control
	{
		TRM::Output::debug("Coulnd't initialize internet commmon controls.");
	}

	SendMessage(main_window, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	WindowObject::WindowObject_Params wo_params;
	Control::Control_Params c_params;
	c_params.parent_handle = main_window;

	//Video format combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	vformat_label.text = L"Video format:";
	vformat_label.SetParameters(wo_params);

	//Video format combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = vformat_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin*4;
		
		if (!vformat_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(vformat_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		formats.push_back(L"Format 1");
		formats.push_back(L"Format 2");

		for (auto it = formats.begin(); it != formats.end(); it++)
		{
			SendMessage(vformat_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		SendMessage(vformat_cb.Handle(), CB_SETCURSEL, (WPARAM)2, (LPARAM)0);
	}

	//Video size combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = vformat_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	vsize_label.text = L"Video size:";
	vsize_label.SetParameters(wo_params);

	//Video size combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = vsize_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;
		
		if (!vsize_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(vsize_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		sizes.push_back(L"1x2");
		sizes.push_back(L"2x4");
		sizes.push_back(L"4x8");

		for (auto it = sizes.begin(); it != sizes.end(); it++)
		{
			SendMessage(vsize_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		SendMessage(vsize_cb.Handle(), CB_SETCURSEL, (WPARAM)2, (LPARAM)0);
	}

	//Video framerate combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = vsize_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	vframerate_label.text = L"Video framerate:";
	vframerate_label.SetParameters(wo_params);

	//Framerate combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = vframerate_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;
		
		if (!vframerate_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(vframerate_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		framerates.push_back(L"2");
		framerates.push_back(L"3");
		framerates.push_back(L"4");

		for (auto it = framerates.begin(); it != framerates.end(); it++)
		{
			SendMessage(vframerate_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		SendMessage(vframerate_cb.Handle(), CB_SETCURSEL, (WPARAM)2, (LPARAM)0);
	}

	//Compression combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = vframerate_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	comp_label.text = L"Compression format:";
	comp_label.SetParameters(wo_params);

	//Compression combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = comp_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;
		
		if (!comp_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(comp_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<MF_Grabber::ImageStream_OutputFormat> formats;
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::NV12);
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::H264);
		formats.push_back(MF_Grabber::ImageStream_OutputFormat::MJPG);
		for (auto it = formats.begin(); it!= formats.end(); it++)
		{
			SendMessage(comp_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)(MF_Grabber::CompressionFormat(*it)).c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		SendMessage(comp_cb.Handle(), CB_SETCURSEL, (WPARAM)2, (LPARAM)0);
	}

	//IP box
	{
		c_params.class_name = WC_IPADDRESS;
		c_params.window_name = L"";
		c_params.style = WS_CHILD | WS_VISIBLE;
		wo_params.left = column_1_left;
		wo_params.top = comp_cb.Top() + font_plus_margin + window_margin;
		wo_params.width = IP_cont_width;
		wo_params.height = font_plus_margin;
		
		if (!IP_box.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(IP_box.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
		LPARAM ip_initial MAKEIPADDRESS(192, 168, 1, 30);
		SendMessage(IP_box.Handle(), IPM_SETADDRESS, 0, ip_initial);
	}

	//Connect button
	{
		c_params.class_name = L"BUTTON";
		c_params.window_name = L"Connect";
		c_params.style = WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON;
		wo_params.left = column_1_left;
		wo_params.top = IP_box.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
		
		if (!connect_button.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(connect_button.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}
	
	//Static control
	{
		c_params.class_name = L"STATIC";
		c_params.window_name = L"";
		c_params.style = WS_CHILD | SS_NOTIFY | SS_OWNERDRAW | SS_SUNKEN;
		wo_params.left = column_2_left;
		wo_params.top = window_margin;
		wo_params.width = 120;
		wo_params.height = 20;
		
		if (!static_control.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	if (!image_stream_window.Initialize(static_control.Handle()))
	{
		return false;
	}
	if (!raw_image_stream.Initialize(image_stream_window.GetDevice()))
	{
		return false;
	}

	return true;
}

void HoloLens_Coordinator_GUI::Update()
{
	TRM::Output::debug("Update called.");
	if (image_stream_window.Initialized())
	{
		raw_image_stream.Update(image_stream_window.GetDevice());
	}
}

void HoloLens_Coordinator_GUI::Repaint()
{
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(main_window, &ps);

	vformat_label.Repaint(default_font, hdc);
	vsize_label.Repaint(default_font, hdc);
	vframerate_label.Repaint(default_font, hdc);
	comp_label.Repaint(default_font, hdc);

	EndPaint(main_window, &ps);

	if (image_stream_window.Initialized())
	{
		image_stream_window.BeginScene(XMFLOAT4(0, 0, 0, 1));
		raw_image_stream.Render(image_stream_window.GetDeviceContext(), image_stream_window.GetProjectionMatricesBuffer());
		image_stream_window.EndScene();
	}
}

void HoloLens_Coordinator_GUI::Resize(int width, int height)
{
	int static_width = width - column_2_left - window_margin;
	int static_height = height - window_margin * 2;
	//This approach can "dock" an object
	SetWindowPos(
		static_control.Handle(),
		NULL, //No insert after preference
		column_2_left,
		window_margin,
		static_width,
		static_height,
		SWP_SHOWWINDOW
	);

	//After resizing the static control, image_resized_flag the D3D_Window and HLC_ImageStream instances.
	image_stream_window.Resize();
	raw_image_stream.Window_Resized(static_width, static_height);
}

void HoloLens_Coordinator_GUI::Destroy()
{
	DeleteObject(default_font);
}

void HoloLens_Coordinator_GUI::Framerate_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Framerate combobox");
}

void HoloLens_Coordinator_GUI::VideoSize_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Video size combobox");
}

void HoloLens_Coordinator_GUI::VideoFormat_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Video format combobox");
}
