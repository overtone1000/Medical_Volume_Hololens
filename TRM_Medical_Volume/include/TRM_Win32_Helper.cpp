#include "TRM_Win32_Helper.h"

int WindowControls::id_counter = 200;

Control::Control()
{
}

Control::~Control()
{
}

bool Control::Create(HINSTANCE hInst, WindowControls* window, Control_Params init_params)
{
	if (created)
	{
		TRM_utils::debug("Already created.");
		return false;
	}
	this->params = init_params;
	params.id = window->AddControl(this);
	params.menu_arg = (HMENU)params.id; //menu argument for children is just their id for handling messages
	this->params.handle = CreateWindow(
		params.class_name.c_str(),
		params.window_name.c_str(),
		params.style,
		params.x_position,
		params.y_position,
		params.width,
		params.height,
		params.parent_handle,
		params.menu_arg,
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

HWND Control::Handle()
{
	return params.handle;
}

const int Control::ID()
{
	return params.id;
}

int Control::Left()
{
	return params.x_position;
}

int Control::Top()
{
	return params.y_position;
}

int Control::Right()
{
	return params.x_position + params.width;
}

int Control::Bottom()
{
	return params.y_position + params.height;
}

std::wstring Control::Text()
{
	return params.window_name;
}

int WindowControls::AddControl(Control * control)
{
	controls[id_counter] = control;
	return id_counter++;
}

bool WindowControls::HandleMessage(int id, WPARAM wParam, LPARAM lParam)
{
	Control* c = controls[id];
	if (c)
	{
		c->HandleMessage(wParam, lParam);
		return true;
	}
	else
	{
		return false;
	}
}

void Label::Repaint(HFONT font)
{
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(this->Handle(), &ps);
	SelectObject(hdc, font);
	SetTextAlign(hdc, TA_BOTTOM | TA_LEFT);
	SetTextColor(hdc, RGB(0, 0, 0));
	SetBkMode(hdc, TRANSPARENT);
	TextOut(hdc, 0, params.height, this->Text().c_str(), this->Text().size());
	EndPaint(this->Handle(), &ps);
}
