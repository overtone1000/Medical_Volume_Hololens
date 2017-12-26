#pragma once

#include "TRM_Win32_Helper.h"
#include "HoloLens_Server.h"
#include <CommCtrl.h> //for IP Address Control
#pragma comment(lib, "Comctl32.lib") //for IP Address Control

class HoloLens_Server_GUI : public HoloLens_Server, public WindowControls
{
	class Connect_Button : public Control
	{
		void HandleMessage(WPARAM wParam, LPARAM lParam);
	};
	class IP_Control : public Control
	{
		void HandleMessage(WPARAM wParam, LPARAM lParam);
	};
	class Static_Control : public Control
	{
		void HandleMessage(WPARAM wParam, LPARAM lParam);
	};
	class Compression_Combobox : public Control
	{
		void HandleMessage(WPARAM wParam, LPARAM lParam);
	};

	Connect_Button connect_button;
	IP_Control IP_box;
	Static_Control static_control;

	HFONT default_font = nullptr;
	const int font_height = 16;
	const int window_margin = 10;

	HWND main_window;

public:
	bool Initialize(HWND main_window);
	void Repaint();
	void Resize(int width, int height);
	void Destroy();
};