#pragma once

//inlcude networking headers first to avoid Winsock2 conflict
#include "..\Network\TCP.h"
#include "..\Network\UDP.h"

//now include DXMathHelper, which includes d3d11.h, which includes windows.h, which includes winsock.h
#include "..\Graphics\D3D\DXMathHelper.h"

#include "..\Graphics\MediaFoundation\MF_Grabber.h"
#include "thread"
#include "..\Medical_Volume\ImageStream_TCPConstants2.h"
#include "chrono"

class HoloLens_Coordinator
{
protected:
	//Console output
	bool sending_message = false;
	void main_console(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis);
	std::thread t_console;
	void asynchronous_console(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis);

	//Main networking loop
	std::thread tcp_maintainer;
	bool continue_tcp = false;
	bool tcp_connection_good = false;
	TCP tcp_client;
	UDP udp_client;
	void main_maintain(TCP* connection);
	void asynchronous_maintain(TCP* connection);

	//Video settings
	MF_Grabber::ImageStream_OutputFormat user_selected_output_format;
 
	int scale_ratio = 1; //this is imposed in post-processing; leave as 1 to disable
public:
	int ConsoleInitialization();
	int ConsoleLoop(std::string IP_address);

	void FindDevices();
	//std::vector<std::wstring> GetDeviceList();
	//void InitializeDevice(int device_index);
	//std::vector<MF_Grabber::Stream>* GetStreams(std::wstring* format, std::wstring* size, std::wstring* framerate);
	//void SetStream(MF_Grabber::Stream* selected_stream);

private:
	MF_Grabber mfg;
};