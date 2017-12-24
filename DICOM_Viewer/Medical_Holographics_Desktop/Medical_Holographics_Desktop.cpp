// Medical_Holographics_Desktop.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "Medical_Holographics_Desktop.h"
#include "TRM_utils.h"
#include "TRM_Win32_Helper.h"
#include <CommCtrl.h> //for IP Address Control
#pragma comment(lib, "Comctl32.lib") //for IP Address Control

#include <string>

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MEDICAL_HOLOGRAPHICS_DESKTOP, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MEDICAL_HOLOGRAPHICS_DESKTOP));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MEDICAL_HOLOGRAPHICS_DESKTOP));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MEDICAL_HOLOGRAPHICS_DESKTOP);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//

HFONT default_font=nullptr;
const int font_height = 16;

Control connect_button;
Control IP_box;
Control static_control;
Control compression_combobox;

HWND main_window;

const int window_margin = 10;

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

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

   main_window = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);
   if (!main_window)
   {
      return FALSE;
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
if (!connect_button.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE)))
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
if (!IP_box.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE)))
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
if (!static_control.Create((HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE)))
{
	return false;
}
SendMessage(static_control.Handle(), WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

ShowWindow(main_window, nCmdShow);
UpdateWindow(main_window);

return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId = LOWORD(wParam);
	switch (message)
	{
		case WM_COMMAND:
		{
			// Parse the menu selections:
			switch (wmId)
			{
			case IDM_ABOUT:
				DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
				break;
			case IDM_EXIT:
				DestroyWindow(hWnd);
				break;
				break;
			default:
			{
				if (wmId == connect_button.ID())
				{
					TRM_utils::debug("Test button clicked.");
				}
				else if (wmId == IP_box.ID())
				{
					TRM_utils::debug("IP_box clicked.");
				}
				else if (wmId == static_control.ID())
				{
					TRM_utils::debug("static_control clicked.");
				}
				else
				{
					return DefWindowProc(hWnd, message, wParam, lParam);
				}
				break;
			}
			}

		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);

			SelectObject(hdc, default_font);

			//std::wstring text = L"Test123";
			//TextOut(hdc,
			//	5, 5,
			//	text.c_str(),
			//	text.size());


			EndPaint(hWnd, &ps);
		}
		break;
		case WM_SIZE:
		{
			int width = LOWORD(lParam);
			int height = HIWORD(lParam);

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
		break;
		case WM_DESTROY:
			PostQuitMessage(0);
			DeleteObject(default_font);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
	}
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
