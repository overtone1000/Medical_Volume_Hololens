#pragma once

#include "..\Common\TRM.h"
#include <map>
#include "Windowsx.h"
#include "Commctrl.h" //for subclassing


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


class Label : public WindowObject
{
public:
	std::wstring text;
	void Repaint(HFONT font, HDC hdc);
};

class Control : public WindowObject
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
	};
protected:
	Control_Params c_params;

public:
	bool Create(HINSTANCE hInst, HMENU id, Control_Params c_init_params, WindowObject_Params wo_init_params);
	std::wstring Text();
};

class MenuParent : public Control
{
private:
	std::map<UINT_PTR, unsigned int> children;
public:
	HMENU menu = CreateMenu();
	MenuParent() {};
	~MenuParent() {};
	void ClearMenu();
	void ClearChecks();
	void SetCheck(int checked_index);

	bool Contains_wmId(int wmId);
	unsigned int IndexOf_wmId(int wmId);
	unsigned int ChildCount();
	void SetMenuItems(std::vector<std::wstring> items, unsigned int id_start);
};
