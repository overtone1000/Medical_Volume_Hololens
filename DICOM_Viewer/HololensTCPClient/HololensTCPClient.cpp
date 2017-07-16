// HololensTCPClient.cpp : Defines the entry point for the console application.


#include "stdafx.h"
#include <iostream>
#include "DXMathHelper.h"
#include "MF_Grabber.h"

const bool enable_TCP = true;

int main(int argc, char* argv[])
{
	//argv[0] is always the program name
	//argv[1] should be the IP address of the hololens

	if (argc < 2)
	{
		TRM_utils::console("Incorrect usage. An argument is expected.");
		TRM_utils::console("Please supply the Hololens IP address.");
		return EXIT_FAILURE;
	}
	if (argc > 2)
	{
		TRM_utils::console("Incorrect usage. Only one argument is expected.");
		TRM_utils::console("Please supply only the Hololens IP address.");
		return EXIT_FAILURE;
	}

	MF_Grabber mfgrabber;
	if (!mfgrabber.FindDevices())
	{
		return EXIT_FAILURE;
	}
	mfgrabber.EnumerateVideoDevicesToConsole();

	int device_index;
	std::cout << "Select a video source: ";
	std::cin >> device_index;

	if (!mfgrabber.InitializeDevice(device_index))
	{
		return EXIT_FAILURE;
	}

	mfgrabber.EnumerateDeviceStreamsToConsole();

	int stream_index;
	std::cout << "Select a device stream: ";
	std::cin >> stream_index;

	int scale_ratio;
	std::cout << "\nEnter an integral scale factor.\nThe resolution will be decreased by this factor along each dimension.\nEnter \"1\" for no scaling.\n";
	std::cin >> scale_ratio;

	mfgrabber.SetScaleRatio(scale_ratio);

	if (!mfgrabber.InitializeStream(stream_index)) //This needs to be called after ScaleRatio
	{
		return EXIT_FAILURE;
	}

	//std::vector<ImageStream_TCPConstants::pixel_b8g8r8a8> imagedata;
	std::vector<unsigned char> imagedata;
		
	TCP tcp_client;

	if (enable_TCP) { tcp_client.StartTCPClient(argv[1], ImageStream_TCPConstants::port); }
	else { TRM_utils::console("\n\n\nTCP Disabled.\n\n\n"); }
	int width = 50;
	int height = 100;

	TCP::CommandHeader ch;
	ch.command = ImageStream_TCPConstants::Commands::set_image_parameters;
	std::vector<int> param_data(2);
	ch.command_length = sizeof(int)*param_data.size();
	//param_data[0] = mfgrabber.GetImageWidth();
	//param_data[1] = mfgrabber.GetImageHeight();
	param_data[0] = mfgrabber.GetResizedImageWidth();
	param_data[1] = mfgrabber.GetResizedImageHeight();

	if (enable_TCP) { tcp_client.SendToServer(ch, (char*)param_data.data()); }

	ch.command = ImageStream_TCPConstants::Commands::update_image_dataNV12;
	//std::vector<XMFLOAT3> image_data(width*height);
	//ch.command_length = sizeof(ImageStream_TCPConstants::pixel_b8g8r8a8)*mfgrabber.GetImagePixelCount();
	ch.command_length = ceil(1.5*mfgrabber.GetResizedImagePixelCount());

	int current_n=0;
	int current_color=0;

	bool continue_loop = true;
	bool image_grab_successful;

	int millis_between_frames = 1000 / mfgrabber.GetMaxFrameRate();
	if (millis_between_frames > 100)
	{
		millis_between_frames = 100;
	}
	TRM_utils::stopwatch sw;
	sw.start();

	TRM_utils::stopwatch sw_image_grab;

	while (continue_loop)
	{
		if (sw.elapsed() >= millis_between_frames)
		{
			sw_image_grab.start();
			image_grab_successful = mfgrabber.GetImage_NV12(&imagedata);
			sw_image_grab.stop();
			if (image_grab_successful)
			{
				if (enable_TCP) { continue_loop = tcp_client.SendToServer(ch, (char*)imagedata.data()); }
				TRM_utils::console("Millis between frames = " + TRM_utils::tostring(sw.elapsed()) + " (target " + TRM_utils::tostring(millis_between_frames) + ")");
				TRM_utils::console("Effective framerate is " + TRM_utils::tostring((1000.0f / (float)sw.elapsed())));
				TRM_utils::console("Image grab time = " + TRM_utils::tostring(sw_image_grab.elapsed()));
				sw_image_grab.reset();
				sw.reset();
				sw.start();
			}
			else
			{
				TRM_utils::console("Image grab failed.");
			}
		}
	}
		
	return EXIT_SUCCESS;
}