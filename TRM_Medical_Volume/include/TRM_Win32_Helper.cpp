#include "TRM_Win32_Helper.h"

int Control::id_counter = 0;

Control::Control()
{
	id = id_counter++;
	menu_arg = (HMENU)id; //menu argument for children is just their id for handling messages
}

Control::~Control()
{
}

bool Control::Create(HINSTANCE hInst)
{
	if (created)
	{
		TRM_utils::debug("Already created.");
		return false;
	}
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
	created = true;
	return this->handle;
}

HWND Control::Handle()
{
	return handle;
}

const int Control::ID()
{
	return id;
}
