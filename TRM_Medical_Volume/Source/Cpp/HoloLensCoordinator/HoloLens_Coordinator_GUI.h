#pragma once

#include "HoloLens_Coordinator.h" //include first because of Winsock2.h
#include "..\Win32\TRM_Win32_Helper.h" //include after because this will include windows.h which includes winsock.h

#include "ImageScene.h"
#include "..\Graphics\D3D\D3D_Control.h"

#include <CommCtrl.h> //for IP Address Control
#pragma comment(lib, "Comctl32.lib") //for IP Address Control
#include <wingdi.h> //for SetBkMode function
#pragma comment(lib, "Gdi32.lib") //for SetBkMode function

class HoloLens_Coordinator_GUI : public HoloLens_Coordinator, public WindowControls
{
	class Device_Combobox : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class Connect_Button : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class IP_Control : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class Compression_Combobox : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class VideoFormat_Combobox : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class VideoSize_Combobox : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};
	class Framerate_Combobox : public Control
	{
		void Handle_WM_COMMAND(WPARAM wParam, LPARAM lParam);
	};

	Label device_cb_label;
	Device_Combobox device_cb;
	Label vformat_label;
	VideoFormat_Combobox vformat_cb;
	Label vsize_label;
	VideoSize_Combobox vsize_cb;
	Label vframerate_label;
	Framerate_Combobox vframerate_cb;
	Label comp_label;
	Compression_Combobox comp_cb;

	Connect_Button connect_button;
	IP_Control IP_box;
	
	ImageScene image_scene;
	
	HFONT default_font = nullptr;
	const int font_height = 16;
	const int window_margin = 10;

	const int IP_cont_width = 120;

	const int font_plus_margin = font_height*1.2;

	const int column_1_left = window_margin;
	const int column_1_width = IP_cont_width;
	const int column_2_left = column_1_left + column_1_width + window_margin;

	HWND main_window;

	std::vector<std::wstring> devices;
	std::vector<std::wstring> formats;
	std::vector<std::wstring> sizes;
	std::vector<std::wstring> framerates;

public:
	bool Initialize(HWND main_window);
	void Update();
	void Repaint();
	void Resize(int width, int height);
	void Destroy();

private:
	bool UpdateDeviceList();
};