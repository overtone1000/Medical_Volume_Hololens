#pragma once


#include "DXMathHelper.h"
#include "MF_Grabber.h"
#include "thread"
#include "TCP.h"
#include "UDP.h"
#include "ImageStream_TCPConstants2.h"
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
	std::vector<std::wstring> formats;
	std::vector<std::wstring> sizes;
	std::vector<std::wstring> framerates;

public:
	int ConsoleInitialization();
	int ConsoleLoop(std::string IP_address);
private:
	MF_Grabber mfg;
};