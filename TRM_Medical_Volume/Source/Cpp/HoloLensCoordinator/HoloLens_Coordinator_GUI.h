#pragma once

#include "HoloLens_Coordinator.h" //include first because of Winsock2.h
#include "..\Win32\TRM_Win32_Helper.h" //include after because this will include windows.h which includes winsock.h

#include "ImageScene.h"
#include "..\Graphics\D3D\D3D_Control.h"

#include <CommCtrl.h> //for IP Address Control
#pragma comment(lib, "Comctl32.lib") //for IP Address Control
#include <wingdi.h> //for SetBkMode function
#pragma comment(lib, "Gdi32.lib") //for SetBkMode function

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp> //color space conversion
#include <opencv2/features2d.hpp> //blob detection
//#pragma comment(lib, "opencv_world342d.lib") //This was instead added to the project linker sections

class HoloLens_Coordinator_GUI : public HoloLens_Coordinator, public WindowControls
{
	class Device_Combobox : public Control
	{
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};
	class Connect_Button : public Control
	{
	public:
		HoloLens_Coordinator_GUI* parent;
		Connect_Button(HoloLens_Coordinator_GUI* parent) { this->parent = parent; }
		~Connect_Button() {};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};
	class IP_Control : public Control
	{
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};
	class Compression_Combobox : public Control
	{
	public:
		HoloLens_Coordinator_GUI* parent;
		Compression_Combobox(HoloLens_Coordinator_GUI* parent) { this->parent = parent; }
		~Compression_Combobox() {};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};
	class Stream_ListView : public Control
	{
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);

		struct PETINFO
		{
			TCHAR szKind[10];
			TCHAR szBreed[50];
			TCHAR szPrice[20];
		};

		PETINFO rgPetInfo[5] =
		{
			{ TEXT("Dog"),  TEXT("Poodle"),     TEXT("$300.00") },
			{ TEXT("Cat"),  TEXT("Siamese"),    TEXT("$100.00") },
			{ TEXT("Fish"), TEXT("Angel Fish"), TEXT("$10.00") },
			{ TEXT("Bird"), TEXT("Parakeet"),   TEXT("$5.00") },
			{ TEXT("Toad"), TEXT("Woodhouse"),  TEXT("$0.25") },
		};
	};

	class MI_Device : public WM_Child
	{
	public:
		int index = -1;
		HoloLens_Coordinator_GUI* parent;
		MI_Device(HoloLens_Coordinator_GUI* parent) { this->parent = parent; }
		~MI_Device() {};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};

	class MI_Device_Parent : public MenuParentEx<MI_Device, HoloLens_Coordinator_GUI>
	{
	public:
		MI_Device_Parent(HoloLens_Coordinator_GUI* parent_windows_controls) {
			this->parent = parent_windows_controls;
		};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};

	class MI_Stream : public WM_Child
	{
	public:
		int index = -1;
		HoloLens_Coordinator_GUI* parent;
		MI_Stream(HoloLens_Coordinator_GUI* parent) { this->parent = parent; }
		~MI_Stream() {};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};

	class MI_Stream_Parent : public MenuParentEx<MI_Stream, HoloLens_Coordinator_GUI>
	{
	public:
		MI_Stream_Parent(HoloLens_Coordinator_GUI* parent_windows_controls) {
			this->parent = parent_windows_controls;
		};
		bool Handle_WM(UINT message, WPARAM wParam, LPARAM lParam);
	};

	

	Label device_cb_label;
	Device_Combobox device_cb;
	Label stream_lv_label;
	Stream_ListView stream_lv;
	Label comp_label;
	Compression_Combobox comp_cb = Compression_Combobox(this);

	HMENU video;
	MI_Device_Parent mi_device_parent = MI_Device_Parent(this);
	MI_Stream_Parent mi_stream_parent = MI_Stream_Parent(this);

	Connect_Button connect_button = Connect_Button(this);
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

	//int init_data_index = 0;
	//std::vector<unsigned char> initial_data[3];
	
public:
	HoloLens_Coordinator_GUI();
	~HoloLens_Coordinator_GUI();

	bool Initialize(HWND main_window);
	void Update();
	void Repaint();
	void Resize(int width, int height);
	void Destroy();

private:
	bool UpdateDeviceList();
	bool UpdateStreamList();
	void ImageLoop();

public:
	void StartImageAcquisition();
	void StartImageStream();

private:
	bool continue_stream = false;
	bool continue_acquisition = false;
	std::thread image_thread;

	//std::vector<unsigned char> image_data;
	cv::Mat initial_image;
	cv::Mat manipulated_image;
	cv::Ptr<cv::SimpleBlobDetector> detector;
	int red_low = 125;
	int red_high = 255;
	int nonred_low = 0;
	int nonred_high = 150;

	ID3D11Texture2D * texture = nullptr;
	ID3D11ShaderResourceView * texture_resourceview = nullptr;

	void UpdateTexture(ID3D11DeviceContext* context);
};