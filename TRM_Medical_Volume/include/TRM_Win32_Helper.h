#pragma once

#include "TRM_utils.h"
#include <map>

class WindowControls;

class Control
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
		int x_position;
		int y_position;
		int width;
		int height;
		HWND parent_handle;
		int id;
		HMENU menu_arg; //menu argument for children is just their id for handling messages, so keep this private until the need arises to do this differently...but this class is intended to make window controls easier to use
		HWND handle;
	};
protected:
	Control_Params params;

public:
	bool Create(HINSTANCE hInst, WindowControls* window, Control_Params params);
	HWND Handle();
	virtual void HandleMessage(WPARAM wParam, LPARAM lParam) = 0;
	const int ID();
	int Left();
	int Top();
	int Right();
	int Bottom();
	std::wstring Text();
};

class Label : public Control
{
public:
	void HandleMessage(WPARAM wParam, LPARAM lParam) {}; //labels don't need to handle messages
	void Repaint(HFONT font);
};

class WindowControls
{
private:
	std::map<int, Control*> controls;
	static int id_counter;
public:
	int AddControl(Control* control); //returns the control ID
	bool HandleMessage(int id, WPARAM wParam, LPARAM lParam);
};