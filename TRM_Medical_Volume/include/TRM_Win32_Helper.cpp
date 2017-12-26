#include "TRM_Win32_Helper.h"

int WindowControls::id_counter = 100;

Control::Control()
{
}

Control::~Control()
{
}

bool Control::Create(HINSTANCE hInst, WindowControls* window)
{
	if (created)
	{
		TRM_utils::debug("Already created.");
		return false;
	}
	id = window->AddControl(this);
	menu_arg = (HMENU)id; //menu argument for children is just their id for handling messages
	this->handle = CreateWindow(
		class_name.c_str(),
		window_name.c_str(),
		style,
		x_position,
		y_position,
		width,
		height,
		parent_handle,
		menu_arg,
		hInst,
		0);
	if (this->handle)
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
	return handle;
}

const int Control::ID()
{
	return id;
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
