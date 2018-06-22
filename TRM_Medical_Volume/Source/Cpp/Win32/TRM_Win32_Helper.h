#pragma once

#include "..\Common\TRM.h"
#include <map>
#include "Windowsx.h"
#include "Commctrl.h" //for subclassing

class WindowControls;

class WM_Child
{
public:
	virtual bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam) = 0;
	const int ID();
	int wm_id;
};

class WindowObject
{
public:
	struct WindowObject_Params
	{
		HWND handle;
		int left;
		int top;
		int width;
		int height;
	};
protected:
	WindowObject_Params wo_params;
public:
	void SetParameters(WindowObject_Params params);
	HWND Handle();
	int Left();
	int Top();
	int Right();
	int Bottom();
};

class Control : public WindowObject, public WM_Child
{
private:
	bool created = false;
public:
	Control();
	~Control();
	
	struct Control_Params
	{
		std::wstring class_name;
		std::wstring window_name;
		long style;
		HWND parent_handle;
		HMENU menu_arg; //menu argument for children is just their id for handling messages, so keep this private until the need arises to do this differently...but this class is intended to make window controls easier to use
	};
protected:
	Control_Params c_params;

public:
	bool Create(HINSTANCE hInst, WindowControls* window, Control_Params c_init_params, WindowObject_Params wo_init_params);
	std::wstring Text();
};


class Label : public WindowObject
{
public:
	std::wstring text;
	void Repaint(HFONT font, HDC hdc);
};

class WindowControls
{
private:
	std::map<int, WM_Child*> controls;
	static int id_counter;
public:
	void AddControl(WM_Child* control); //returns the control ID
	bool Handle_WM(int wmId, UINT message, WPARAM wParam, LPARAM lParam);
};