#include "HoloLens_Server_GUI.h"

void HoloLens_Server_GUI::Connect_Button::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Test button clicked.");
}

void HoloLens_Server_GUI::IP_Control::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("IP Control clicked.");
}

void HoloLens_Server_GUI::Static_Control::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Static control clicked.");
}

void HoloLens_Server_GUI::Compression_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Compression control clicked.");
}


bool HoloLens_Server_GUI::Initialize(HWND application_main_window)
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
		TRM_utils::debug("Font creation failed.");
	}

	INITCOMMONCONTROLSEX  ccinit;
	ccinit.dwICC = ICC_INTERNET_CLASSES;
	ccinit.dwSize = sizeof(INITCOMMONCONTROLSEX);
	if (!InitCommonControlsEx(&ccinit)) //Enable the IP control
	{
		TRM_utils::debug("Coulnd't initialize internet commmon controls.");
	}

	SendMessage(main_window, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	Control::Control_Params params;
	params.parent_handle = main_window;
	//Video format combobox label
	{
		params.class_name = L"STATIC";
		params.window_name = L"Video format:";
		params.style = WS_CHILD | SS_OWNERDRAW | WS_VISIBLE;
		params.x_position = column_1_left;
		params.y_position = window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin;
		
		if (!vformat_label.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(vformat_label.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
		HDC cont_hdc = GetDC(NULL);
		SetBkColor(cont_hdc, RGB(230, 230, 5));
		//std::wstring str=L"Video format:";
		//SetWindowText(vformat_label.Handle(), str.c_str());
	}

	//Video format combobox
	{
		params.class_name = WC_COMBOBOX;
		params.window_name = L"";
		params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		params.x_position = column_1_left;
		params.y_position = vformat_label.Bottom() + window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin*4;
		
		if (!vformat_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(vformat_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<std::wstring> formats;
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

	//Video size combobox
	{
		params.class_name = WC_COMBOBOX;
		params.window_name = L"";
		params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		params.x_position = column_1_left;
		params.y_position = vformat_cb.Top() + font_plus_margin + window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin * 4;
		
		if (!vsize_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(vsize_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<std::wstring> sizes;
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

	//Framerate combobox
	{
		params.class_name = WC_COMBOBOX;
		params.window_name = L"";
		params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		params.x_position = column_1_left;
		params.y_position = vsize_cb.Top() + font_plus_margin + window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin * 4;
		
		if (!vframerate_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(vframerate_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<std::wstring> framerates;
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

	//Compression combobox
	{
		params.class_name = WC_COMBOBOX;
		params.window_name = L"";
		params.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE | WS_VSCROLL;
		params.x_position = column_1_left;
		params.y_position = vframerate_cb.Top() + font_plus_margin + window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin * 4;
		
		if (!comp_cb.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(comp_cb.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

		std::vector<std::wstring> compression_formats;
		compression_formats.push_back(L"Uncompressed");
		compression_formats.push_back(L"h264");
		compression_formats.push_back(L"MJPEG");

		for (auto it = compression_formats.begin(); it != compression_formats.end(); it++)
		{
			SendMessage(comp_cb.Handle(), CB_ADDSTRING, 0, (LPARAM)it->c_str());
		}

		// Send the CB_SETCURSEL message to display an initial item 
		//  in the selection field  
		SendMessage(comp_cb.Handle(), CB_SETCURSEL, (WPARAM)2, (LPARAM)0);
	}

	//IP box
	{
		params.class_name = WC_IPADDRESS;
		params.window_name = L"";
		params.style = WS_CHILD;
		params.x_position = column_1_left;
		params.y_position = comp_cb.Top() + font_plus_margin + window_margin;
		params.width = IP_cont_width;
		params.height = font_plus_margin;
		
		if (!IP_box.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(IP_box.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
		LPARAM ip_initial MAKEIPADDRESS(192, 168, 1, 30);
		SendMessage(IP_box.Handle(), IPM_SETADDRESS, 0, ip_initial);
	}

	//Connect button
	{
		params.class_name = L"BUTTON";
		params.window_name = L"OK";
		params.style = WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON;
		params.x_position = column_1_left;
		params.y_position = IP_box.Bottom() + window_margin;
		params.width = column_1_width;
		params.height = font_plus_margin;
		
		if (!connect_button.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(connect_button.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}
	
	//Static control
	{
		params.class_name = L"STATIC";
		params.window_name = L"";
		params.style = WS_CHILD | SS_NOTIFY | SS_OWNERDRAW | SS_SUNKEN;
		params.x_position = column_2_left;
		params.y_position = window_margin;
		params.width = 120;
		params.height = 20;
		
		if (!static_control.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this, params))
		{
			return false;
		}
		SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	}
	
	return true;
}

void HoloLens_Server_GUI::Repaint()
{
	vformat_label.Repaint(default_font);
	vsize_label.Repaint(default_font);
	vframerate_label.Repaint(default_font);
	comp_label.Repaint(default_font);
}

void HoloLens_Server_GUI::Resize(int width, int height)
{
	//This approach can "dock" an object
	SetWindowPos(
		static_control.Handle(),
		NULL, //No insert after preference
		column_2_left,
		window_margin,
		width - column_2_left - window_margin,
		height - window_margin*2,
		SWP_SHOWWINDOW
	);
}

void HoloLens_Server_GUI::Destroy()
{
	DeleteObject(default_font);
}

void HoloLens_Server_GUI::Framerate_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Framerate combobox");
}

void HoloLens_Server_GUI::VideoSize_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Video size combobox");
}

void HoloLens_Server_GUI::VideoFormat_Combobox::HandleMessage(WPARAM wParam, LPARAM lParam)
{
	TRM_utils::debug("Video format combobox");
}
