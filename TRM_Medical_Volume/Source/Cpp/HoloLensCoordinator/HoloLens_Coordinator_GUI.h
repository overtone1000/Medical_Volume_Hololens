#pragma once

#include "HoloLens_Coordinator.h" //include first because of Winsock2.h
#include "..\Win32\TRM_Win32_Helper.h" //include after because this will include windows.h which includes winsock.h
#include "..\Win32\TRM_Win32.h"

#include "..\Graphics\D3D\cvMatScene.h"
#include "..\Graphics\D3D\D3D_Control.h"

#include <CommCtrl.h> //for IP Address Control
#pragma comment(lib, "Comctl32.lib") //for IP Address Control
#include <wingdi.h> //for SetBkMode function
#pragma comment(lib, "Gdi32.lib") //for SetBkMode function

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp> //color space conversion
#include <opencv2/features2d.hpp> //blob detection
#include <opencv2/highgui.hpp> //image saving and loading
//#pragma comment(lib, "opencv_world342d.lib") //This was instead added to the project linker sections

#define DEVICE_COMBOBOX_ID 200
#define CONNECT_BUTTON_ID 201
#define IP_CONTROL 202
#define COMPRESSION_COMBOBOX 203
#define SAVE_TO_FILE 204
#define LOAD_FROM_FILE 205
#define IMAGE_SCENE 206
#define PAUSE_STREAM 207

#define DEVICE_ID_START 1001 //Start numbering for devices and streams at 1001.

class HoloLens_Coordinator_GUI : public HoloLens_Coordinator
{

protected:
	class cvMatScene_Raw
	{

	};
	class cvMatScene_Manipulated
	{

	};
protected:
	Label device_cb_label;
	Control device_cb;
	Label stream_lv_label;
	Control stream_lv;
	Label comp_label;
	Control comp_cb;

	HMENU video;
	MenuParent mi_device_parent;
	MenuParent mi_stream_parent;

	bool stream_paused = false;

	Control connect_button;
	Control IP_box;

	cvMatScene scene_raw;
	cvMatScene scene_manipulated;
	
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
	LRESULT HandleWM(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
	void Update();
	void Repaint();
	void Resize(int width, int height);
	void Destroy();

private:
	bool UpdateDeviceList();
	bool UpdateStreamList();
	void AcquisitionLoop();
	void ManipulationLoop();

public:
	void StartImageAcquisition();
	void StartManipulation();
	void StartImageStream();

private:

	cv::Mat ManipulateImage();
	bool continue_stream = false;
	bool continue_acquisition = false;

	cv::Mat image_for_manipulation;

	bool image_available_for_manipulation = false;
	bool continue_manipulation = false;

	std::thread image_thread;
	std::thread manipulation_thread;

	//std::vector<unsigned char> image_data;
	//cv::Mat initial_image;
	//cv::Mat manipulated_image;
	cv::Ptr<cv::SimpleBlobDetector> detector;
	int red_low = 125;
	int red_high = 255;
	int nonred_low = 0;
	int nonred_high = 150;


};