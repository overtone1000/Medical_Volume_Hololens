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

class MenuParent : public WM_Child
{
public:
	HMENU menu=CreateMenu();
};

template<typename Child_Type, typename Parent_Type> class MenuParentEx : public MenuParent
{
public:
	Parent_Type* parent = nullptr;
	std::vector<Child_Type*> children;
	MenuParentEx() {};
	~MenuParentEx() {
		for (auto it = children.begin(); it != children.end(); it++)
		{
			delete (*it);
			(*it) = nullptr;
		}
	};
	void ClearMenu()
	{
		int menu_item_count = GetMenuItemCount(this->menu);
		for (int n = 0; n < menu_item_count; n++)
		{
			DeleteMenu(this->menu, 0, MF_BYPOSITION);
		}
	};
	void ClearChecks()
	{
		int menu_item_count = GetMenuItemCount(this->menu);
		MENUITEMINFO info;
		ZeroMemory(&info, sizeof(info));
		info.cbSize = sizeof(MENUITEMINFO);
		info.fMask = MIIM_STATE;
		info.fState = MFS_UNCHECKED;
		bool result;
		
		for (int n = 0; n < menu_item_count; n++)
		{
			result = SetMenuItemInfo(this->menu, n, true, &info);
			if (!result)
			{
				TRM::Output::debug(TRM::Strings::tohex(GetLastError()));
			}
		}
	}
	void SetCheck(int checked_index)
	{
		MENUITEMINFO info;
		ZeroMemory(&info, sizeof(info));
		info.cbSize = sizeof(MENUITEMINFO);
		info.fMask = MIIM_STATE;
		info.fState = MFS_CHECKED;
		bool result;
		result = SetMenuItemInfo(this->menu, checked_index, true, &info);
		if (!result)
		{
			TRM::Output::debug(TRM::Strings::tohex(GetLastError()));
		}
	}
	bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam) { return false; };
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
	std::map<HMENU, WM_Child*> menu_parents;
	static int id_counter;
public:
	void AddControl(WM_Child* control); //returns the control ID
	void AddMenuParent(MenuParent* menuparent);
	bool Handle_WM(int wmId, UINT message, WPARAM wParam, LPARAM lParam);
};