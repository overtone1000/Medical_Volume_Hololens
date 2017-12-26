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


bool HoloLens_Server_GUI::Initialize(HWND main_window)
{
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

	const int IP_cont_width = 120;
	const int IP_cont_height = 20;

	const int static_cont_width = 400;
	const int static_cont_height = 400;

	connect_button.class_name = L"BUTTON";
	connect_button.window_name = L"OK";
	connect_button.style = WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON;
	connect_button.x_position = 5;
	connect_button.y_position = 20;
	connect_button.width = 100;
	connect_button.height = 20;
	connect_button.parent_handle = main_window;
	if (!connect_button.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this))
	{
		return false;
	}
	SendMessage(connect_button.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	/*
	test_textbox = CreateWindow(
	L"EDIT",
	L"",
	WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL | ES_WANTRETURN,
	350,
	470,
	100,
	50,
	main_window,
	(HMENU)test_textbox_id,
	hInst,
	0);
	if (!test_textbox)
	{
	return false;
	}
	SendMessage(test_textbox, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	*/

	IP_box.class_name = WC_IPADDRESS;
	IP_box.window_name = L"";
	IP_box.style = WS_CHILD;
	IP_box.x_position = 90;
	IP_box.y_position = 14;
	IP_box.width = 120;
	IP_box.height = 20;
	IP_box.parent_handle = main_window;
	if (!IP_box.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this))
	{
		return false;
	}
	SendMessage(IP_box.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
	LPARAM ip_initial MAKEIPADDRESS(192, 168, 1, 30);
	SendMessage(IP_box.Handle(), IPM_SETADDRESS, 0, ip_initial);

	static_control.class_name = L"STATIC";
	static_control.window_name = L"";
	static_control.style = WS_CHILD | SS_NOTIFY | SS_OWNERDRAW | SS_SUNKEN;
	static_control.x_position = 90;
	static_control.y_position = 14;
	static_control.width = 120;
	static_control.height = 20;
	static_control.parent_handle = main_window;
	if (!static_control.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE), this))
	{
		return false;
	}
	SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

	return true;
}

void HoloLens_Server_GUI::Repaint()
{
}

void HoloLens_Server_GUI::Resize(int width, int height)
{
	//This approach can "dock" an object
	SetWindowPos(
		IP_box.Handle(),
		NULL, //No insert after preference
		width - IP_box.width - window_margin,
		window_margin,
		IP_box.width,
		IP_box.height,
		SWP_SHOWWINDOW
	);
	SetWindowPos(
		static_control.Handle(),
		NULL, //No insert after preference
		width - static_control.width - window_margin,
		window_margin + IP_box.width + window_margin,
		static_control.width,
		static_control.height,
		SWP_SHOWWINDOW
	);
}

void HoloLens_Server_GUI::Destroy()
{
	DeleteObject(default_font);
}