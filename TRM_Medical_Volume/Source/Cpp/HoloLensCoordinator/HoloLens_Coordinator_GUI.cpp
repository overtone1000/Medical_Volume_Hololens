#include "HoloLens_Coordinator_GUI.h"



void HoloLens_Coordinator_GUI::Connect_Button::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Test button clicked.");
}

void HoloLens_Coordinator_GUI::IP_Control::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("IP Control clicked.");
}

void HoloLens_Coordinator_GUI::Compression_Combobox::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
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
	if (!InitCommonControlsEx(&ccinit)) //LockEngine the IP control
	{
		TRM::Output::debug("Coulnd't initialize internet commmon controls.");
	}

	SendMessage(main_window, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	WindowObject::WindowObject_Params wo_params;
	Control::Control_Params c_params;
	c_params.parent_handle = main_window;

	//Device combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin;
	}
	device_cb_label.text = L"Video device:";
	device_cb_label.SetParameters(wo_params);

	//Device combobox
	{
		c_params.class_name = WC_COMBOBOX;
		c_params.window_name = L"";
		c_params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		wo_params.left = column_1_left;
		wo_params.top = device_cb_label.Bottom() + window_margin;
		wo_params.width = column_1_width;
		wo_params.height = font_plus_margin * 4;

		if (!device_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, c_params, wo_params))
		{
			return false;
		}
		SendMessage(device_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}

	UpdateDeviceList();

	//Video format combobox label
	{
		wo_params.left = column_1_left;
		wo_params.top = device_cb.Top() + font_plus_margin + window_margin;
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

	//Image window (creates its own control)
	{
		wo_params.left = column_2_left;
		wo_params.top = window_margin;
		wo_params.width = 120;
		wo_params.height = 20;
		if (!image_scene.Initialize(main_window,this,wo_params))
		{
			TRM::Output::debug("Couldn't initialize image scene.");
			return false;
		}
	}

	return true;
}

void HoloLens_Coordinator_GUI::Update()
{
	//TRM::Output::debug("Update called.");
	image_scene.Update();
}

void HoloLens_Coordinator_GUI::Repaint()
{
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(main_window, &ps);

	device_cb_label.Repaint(default_font, hdc);
	vformat_label.Repaint(default_font, hdc);
	vsize_label.Repaint(default_font, hdc);
	vframerate_label.Repaint(default_font, hdc);
	comp_label.Repaint(default_font, hdc);

	EndPaint(main_window, &ps);
}

void HoloLens_Coordinator_GUI::Resize(int width, int height)
{
	int static_width = width - column_2_left - window_margin;
	int static_height = height - window_margin * 2;
	
	image_scene.Window_Resized(column_2_left,window_margin,static_width,static_height);
}

void HoloLens_Coordinator_GUI::Destroy()
{
	DeleteObject(default_font);
}

bool HoloLens_Coordinator_GUI::UpdateDeviceList()
{
	if (!mfg.FindDevices())
	{
		return false;
	}
	std::vector<std::string>* new_devices = mfg.GetDeviceList();
	devices.clear();

	for (auto it = new_devices->begin(); it != new_devices->end(); it++)
	{
		devices.push_back(TRM::Strings::towstring(*it));
	}

	LRESULT res;
	res = SendMessage(device_cb.Handle(), CB_RESETCONTENT, 0, 0);
	if (res < 0)
	{
		TRM::Output::debug("Couldn't empty combobox.");
		return false;
	}

	for (auto it = devices.begin(); it != devices.end(); it++)
	{
		SendMessage(device_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
	}

	// Send the CB_SETCURSEL message to display an initial item 
	//  in the selection field  
	SendMessage(device_cb.Handle(), CB_SETCURSEL, (WPARAM)0, (LPARAM)0);

	return true;
}

void HoloLens_Coordinator_GUI::Framerate_Combobox::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Framerate combobox");
}

void HoloLens_Coordinator_GUI::VideoSize_Combobox::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Video size combobox");
}

void HoloLens_Coordinator_GUI::VideoFormat_Combobox::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Video format combobox");
}

void HoloLens_Coordinator_GUI::Device_Combobox::Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam)
{
	TRM::Output::debug("Combobox device control clicked.");
}
