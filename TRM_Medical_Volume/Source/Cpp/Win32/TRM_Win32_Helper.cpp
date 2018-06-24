#include "TRM_Win32_Helper.h"

int WindowControls::id_counter = 200;

Control::Control()
{
}

Control::~Control()
{
}

bool Control::Create(HINSTANCE hInst, WindowControls* window, Control_Params c_init_params, WindowObject_Params wo_init_params)
{
	if (created)
	{
		TRM::Output::debug("Already created.");
		return false;
	}
	this->c_params = c_init_params;
	this->WindowObject::SetParameters(wo_init_params);
	window->AddControl(this);
	c_params.menu_arg = (HMENU)this->ID(); //menu argument for children is just their id for handling messages
	
	this->wo_params.handle = CreateWindow(
		c_params.class_name.c_str(),
		c_params.window_name.c_str(),
		c_params.style,
		wo_params.left,
		wo_params.top,
		wo_params.width,
		wo_params.height,
		c_params.parent_handle,
		c_params.menu_arg,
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

const int WM_Child::ID()
{
	return wm_id;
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

void WindowControls::AddControl(WM_Child * control)
{
	control->wm_id = id_counter++;
	controls[control->ID()] = control;
}

void WindowControls::AddMenuParent(MenuParent * menuparent)
{
	menu_parents[menuparent->menu] = menuparent;
}

bool WindowControls::Handle_WM(int wmId, UINT message, WPARAM wParam, LPARAM lParam)
{
	WM_Child* c = controls[wmId];
	if (c)
	{
		return c->Handle_WM(message, wParam, lParam);
	}
	
	c = menu_parents[(HMENU)wmId];
	if (c)
	{
		return c->Handle_WM(message, wParam, lParam);
	}

	return false;
}

void Label::Repaint(HFONT font, HDC hdc)
{
	SelectObject(hdc, font);
	SetTextAlign(hdc, TA_BASELINE | TA_LEFT);
	SetTextColor(hdc, RGB(0, 0, 0));
	SetBkMode(hdc, TRANSPARENT);
	TextOut(hdc, Left(), Bottom(), this->text.c_str(), this->text.size());
}