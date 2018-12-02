// Medical_Holographics_Desktop.cpp : Defines the entry point for the application.
//

#include "stdafx.h"

#include "HoloLens_Coordinator_GUI.h"

#include "Medical_Holographics_Desktop.h"

#include <string>

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar window_name
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

HoloLens_Coordinator_GUI gui;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
	TRM::Output::console("Starting Medical Holographics Desktop.");
	//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Starting");
	try
	{
		UNREFERENCED_PARAMETER(hPrevInstance);
		UNREFERENCED_PARAMETER(lpCmdLine);

		
		//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Initializing Components");
		// Initialize_Components global strings
		LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
		LoadStringW(hInstance, IDC_MEDICAL_HOLOGRAPHICS_DESKTOP, szWindowClass, MAX_LOADSTRING);
		MyRegisterClass(hInstance);

		//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Initialization Application");
		// Perform application initialization:
		if (!InitInstance(hInstance, nCmdShow))
		{
			TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Couldn't initialize application instance.");
			return FALSE;
		}

		HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MEDICAL_HOLOGRAPHICS_DESKTOP));

		MSG msg;

		//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Starting main message loop");
		// Main message loop:
		bool continue_loop = true;
		while (continue_loop)
		{
			if (GetMessage(&msg, nullptr, 0, 0))
			{
				if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
				{
					TranslateMessage(&msg);
					DispatchMessage(&msg);
				}
			}
			else
			{
				continue_loop = false;
			}
		}

		//TRM::Win32Common::ShowTaskDialog(L"Medical Holographics Desktop", L"Exiting main message loop");
		return (int)msg.wParam;
	}
	catch (const std::exception& e)
	{
		TRM::Output::console(e.what());
		TRM::Win32Common::ShowTaskDialog(L"Error", TRM::Strings::towstring(e.what()));
		return EXIT_FAILURE;
	}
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

HWND main_window;

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   main_window = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
	   CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);
   if (!main_window)
   {
	   return FALSE;
   }

   if (!gui.Initialize(main_window))
   {
	   return false;
   }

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
	if (message == WM_COMMAND)
	{
		int wmId = LOWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
		case IDM_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			return 0;
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			return 0;
			break;
		default:
			break;
		}
	}

	return gui.HandleWM(hWnd, message, wParam, lParam);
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
