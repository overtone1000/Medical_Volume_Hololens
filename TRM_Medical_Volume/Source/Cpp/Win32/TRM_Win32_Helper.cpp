#include "TRM_Win32_Helper.h"

Control::Control()
{
}

Control::~Control()
{
}

bool Control::Create(HINSTANCE hInst, HMENU id, Control_Params c_init_params, WindowObject_Params wo_init_params)
{
	if (created)
	{
		TRM::Output::debug("Already created.");
		return false;
	}
	this->c_params = c_init_params;
	this->WindowObject::SetParameters(wo_init_params);
	
	this->wo_params.handle = CreateWindow(
		c_params.class_name.c_str(),
		c_params.window_name.c_str(),
		c_params.style,
		wo_params.left,
		wo_params.top,
		wo_params.width,
		wo_params.height,
		c_params.parent_handle,
		id,
		hInst,
		0);

	if (this->Handle())
	{
		created = true;
		return true;
	}
	else
	{
		return false;
	}
}

void WindowObject::SetParameters(WindowObject_Params params)
{
	wo_params = params;
}

HWND WindowObject::Handle()
{
	return wo_params.handle;
}

int WindowObject::Left()
{
	return wo_params.left;
}

int WindowObject::Top()
{
	return wo_params.top;
}

int WindowObject::Right()
{
	return wo_params.left + wo_params.width;
}

int WindowObject::Bottom()
{
	return wo_params.top + wo_params.height;
}

std::wstring Control::Text()
{
	return c_params.window_name;
}

void Label::Repaint(HFONT font, HDC hdc)
{
	SelectObject(hdc, font);
	SetTextAlign(hdc, TA_BASELINE | TA_LEFT);
	SetTextColor(hdc, RGB(0, 0, 0));
	SetBkMode(hdc, TRANSPARENT);
	TextOut(hdc, Left(), Bottom(), this->text.c_str(), this->text.size());
}

void MenuParent::ClearMenu()
{
	int menu_item_count = GetMenuItemCount(this->menu);
	for (int n = 0; n < menu_item_count; n++)
	{
		DeleteMenu(this->menu, 0, MF_BYPOSITION);
	}
}

void MenuParent::ClearChecks()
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

void MenuParent::SetCheck(int checked_index)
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

bool MenuParent::Contains_wmId(int wmId)
{
	return children.count(wmId) > 0;
}

unsigned int MenuParent::IndexOf_wmId(int wmId)
{
	return children[wmId];
}

unsigned int MenuParent::ChildCount()
{
	return children.size();
}

void MenuParent::SetMenuItems(std::vector<std::wstring> items, unsigned int id_start)
{
	ClearMenu();
	children.clear();

	for (unsigned int n = 0; n<items.size(); n++)
	{
		UINT_PTR id = (UINT_PTR)(n + id_start);
		children[id] = n;
		AppendMenuW(menu, NULL, id, items[n].c_str());
	}
}
