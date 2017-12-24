#pragma once

#include "TRM_utils.h"

class Control
{
private:
	static int id_counter;
	int id;
	HMENU menu_arg; //menu argument for children is just their id for handling messages, so keep this private until the need arises to do this differently...but this class is intended to make window controls easier to use
	HWND handle;
	bool created = false;
public:
	Control();
	~Control();
	
	std::wstring class_name;
	std::wstring window_name;
	long style;
	int x_position;
	int y_position;
	int width;
	int height;
	HWND parent_handle;
	bool Create(HINSTANCE hInst);
	HWND Handle();
	const int ID();
};