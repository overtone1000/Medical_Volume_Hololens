// Medical_Holographics_Desktop.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "Medical_Holographics_Desktop.h"
#include "TRM_utils.h"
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

const int test_button_id = 100;
const int test_textbox_id = 101;
const int IP_cont_id = 102;
const int static_cont_id = 103; //This should be the right control for Direct3D to draw and control

HWND main_window;
HWND test_button;
HWND test_textbox;
HWND IP_cont;
HWND static_cont;

const int window_margin = 10;

const int text_box_width = 200;
const int text_box_height = font_height*1.2;

const int IP_cont_width = 120;
const int IP_cont_height = 20;

const int static_cont_width = 400;
const int static_cont_height = 400;

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   default_font = CreateFont(
	   font_height, //default height
	   0, //default width
	   0, //no escapement,
	   0, //zero orientation
	   FW_DONTCARE, //default weight
	   false, //no italics
	   false, //no underline
	   false, //no strikeout
	   DEFAULT_CHARSET, //default charset
	   OUT_DEFAULT_PRECIS, //default font mapper
	   CLIP_DEFAULT_PRECIS, //default clipping
	   DEFAULT_QUALITY, //default quality
	   FF_DONTCARE | DEFAULT_PITCH, //default pitch and family
	   _T("Segoe UI")
   );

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

   test_button = CreateWindow(
	   L"BUTTON",  // Predefined class; Unicode assumed 
	   L"OK",      // Button text 
	   WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,  // Styles 
	   5,         // x position 
	   20,         // y position 
	   100,        // Button width
	   100,        // Button height
	   main_window,     // Parent window
	   (HMENU)test_button_id,       // the menu argument for children is their id for handling messages
	   (HINSTANCE)GetWindowLong(main_window, GWL_HINSTANCE),
	   NULL);      // Pointer not needed.
   if (!test_button)
   {
	   return false;
   }
   SendMessage(test_button, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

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

   IP_cont = CreateWindow(
	   WC_IPADDRESS,
	   L"",
	   WS_CHILD,
	   90,
	   14,
	   120,
	   20,
	   main_window,
	   (HMENU)IP_cont_id,
	   hInst,
	   0);
   if (!IP_cont)
   {
	   return false;
   }
   SendMessage(IP_cont, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));
   LPARAM ip_initial MAKEIPADDRESS(192,168,1,30);
   SendMessage(IP_cont, IPM_SETADDRESS, 0, ip_initial);

   static_cont = CreateWindow(
	   L"STATIC",
	   L"",
	   WS_CHILD | SS_NOTIFY | SS_OWNERDRAW | SS_SUNKEN,
	   90,
	   14,
	   120,
	   20,
	   main_window,
	   (HMENU)static_cont_id,
	   hInst,
	   0);
   if (!static_cont)
   {
	   return false;
   }
   SendMessage(static_cont, WM_SETFONT, (WPARAM)default_font, (LPARAM)MAKELONG(TRUE, 0));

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
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
			case test_button_id:
			{
				TRM_utils::debug("Test button clicked.");
			}
			break;	
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

			SelectObject(hdc, default_font);

			std::wstring text = L"Test123";
			TextOut(hdc,
				5, 5,
				text.c_str(),
				text.size());

			
            EndPaint(hWnd, &ps);
        }
        break;
	case WM_SIZE:
	{
		int width = LOWORD(lParam);
		int height = HIWORD(lParam);

		//This approach can "dock" an object
		SetWindowPos(
			IP_cont,
			NULL, //No insert after preference
			width - IP_cont_width - window_margin,
			window_margin,
			IP_cont_width,
			IP_cont_height,
			SWP_SHOWWINDOW
		);
		SetWindowPos(
			static_cont,
			NULL, //No insert after preference
			width - static_cont_width - window_margin,
			window_margin+IP_cont_height+window_margin,
			static_cont_width,
			static_cont_height,
			SWP_SHOWWINDOW
		);
		SetWindowPos(
			test_textbox,
			NULL, //No insert after preference
			width - text_box_width - window_margin,
			height - text_box_height - window_margin,
			text_box_width,
			text_box_height,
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
