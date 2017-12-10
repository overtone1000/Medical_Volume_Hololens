// HololensTCPClient.cpp : Defines the entry point for the console application.


#include "stdafx.h"
#include <iostream>
#include "DXMathHelper.h"
#include "MF_Grabber.h"
#include "thread"
#include "TCP.h"
#include "UDP.h"
#include "ImageStream_TCPConstants2.h"
#include "chrono"
const bool enable_TCP = true;


bool sending_message = false;
void main_console(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis)
{
	std::string message =
		TRM_utils::tostring((float)framecount*1000.0 / (float)messagetime) +
		" fps (" +
		TRM_utils::tostring(round((float)image_grab_millis / (float)messagetime * 100)) +
		"%% grabbing image, " +
		TRM_utils::tostring(round((float)tcp_millis / (float)messagetime * 100)) +
		"%% TCP comm, " +
		TRM_utils::tostring(round((float)idle_millis / (float)messagetime * 100)) +
		"%% waiting)" +
		TRM_utils::tostring(framecount*bits_per_frame/(float)messagetime/1E3f) +
		" Mbps"
		;

	TRM_utils::console(message);
	sending_message = false;
}

std::thread t_console;
void asynchronous_console(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis)
{
	if (!sending_message)
	{
		if (t_console.joinable())
		{
			t_console.join();
		}
		sending_message = true;
		t_console = std::thread(main_console, framecount, bits_per_frame, messagetime, image_grab_millis, tcp_millis, idle_millis);
	}
}

std::thread tcp_maintainer;
bool continue_tcp = false;
bool tcp_connection_good = false;
void main_TCP_maintain(TCP* connection)
{
	using namespace std::chrono_literals;
	TCP::CommandHeader ch;
	ch.command = ImageStream_TCPConstants::Commands::handshake;
	ch.command_length = 0;
	while (continue_tcp)
	{
		tcp_connection_good=connection->SendToServer(ch,nullptr);
		continue_tcp = tcp_connection_good;
		std::this_thread::sleep_for(5s);
	}
}

void asynchronous_TCP_maintain(TCP* connection)
{
	continue_tcp = false;
	if (tcp_maintainer.joinable())
	{
		tcp_maintainer.join();
	}
	continue_tcp = true;
	tcp_connection_good = true;
	tcp_maintainer = std::thread(main_TCP_maintain, connection);
}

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
	std::cout << "\n";
	std::cout << "Select a video source: ";
	std::cin >> device_index;

	if (!mfgrabber.InitializeDevice(device_index))
	{
		return EXIT_FAILURE;
	}

	std::cout << "\n";
	mfgrabber.EnumerateDeviceStreamsToConsole();

	int stream_index;
	std::cout << "Select a device stream: ";
	std::cin >> stream_index;

	int scale_ratio=1;
	//For now, try this with no scaling.
	//std::cout << "\nEnter an integral scale factor.\nThe resolution will be decreased by this factor along each dimension.\nEnter \"1\" for no scaling.\n";
	//std::cin >> scale_ratio;
	mfgrabber.SetScaleRatio(scale_ratio);

	int user_selected_output_format_int;
	std::cout << "\n";
	std::cout << MF_Grabber::ImageStream_OutputFormat::NV12 << ". Uncompressed (NV12)\n"; 
	std::cout << MF_Grabber::ImageStream_OutputFormat::H264 << ". Compressed (h.264)\n";
	std::cout << MF_Grabber::ImageStream_OutputFormat::MJPG << ". Compressed (MJPG)\n";
	std::cout << "Select output format:";
	std::cin >> user_selected_output_format_int;
	MF_Grabber::ImageStream_OutputFormat user_selected_output_format = (MF_Grabber::ImageStream_OutputFormat)user_selected_output_format_int;

	if (!mfgrabber.InitializeStream(stream_index)) //This needs to be called after ScaleRatio
	{
		return EXIT_FAILURE;
	}

	TCP tcp_client;
	UDP udp_client;

	int current_n=0;
	int current_color=0;

	bool continue_loop = true;
	bool initialize_TCP = true;
	bool image_grab_successful;

	int target_millis_between_frames = 1000 / mfgrabber.GetMaxFrameRate();
	if (target_millis_between_frames > 100)
	{
		target_millis_between_frames = 100;
	}
	TRM_utils::stopwatch sw_total;
	sw_total.start();

	TRM_utils::stopwatch sw_image_grab;
	TRM_utils::stopwatch sw_tcp;
	TRM_utils::stopwatch sw_idle;

	int this_millis_between_frames;

	TCP::CommandHeader ch;

	TRM_utils::stopwatch sw_message;
	sw_message.start();
	int message_millis = 5000;
	int framecount = 0;


	//int bytes_per_frame=0;

	while (continue_loop)
	{
		if (initialize_TCP)
		{
			if (enable_TCP) {
				tcp_client.StartTCPClient(argv[1], ImageStream_TCPConstants::TCP_Port);
				asynchronous_TCP_maintain(&tcp_client);
				udp_client.StartUDPSender(argv[1], ImageStream_TCPConstants::UDP_Port);
			}
			else { TRM_utils::console("\n\n\nTCP Disabled.\n\n\n"); }
			int width = 50;
			int height = 100;

			ch.command = ImageStream_TCPConstants::Commands::set_image_parameters;
			std::vector<int> param_data(2);
			ch.command_length = sizeof(int)*param_data.size();
			//param_data[0] = mfgrabber.GetImageWidth();
			//param_data[1] = mfgrabber.GetImageHeight();
			param_data[0] = mfgrabber.GetResizedImageWidth();
			param_data[1] = mfgrabber.GetResizedImageHeight();

			bool initialization_success = false;
			if (enable_TCP) { 
				initialization_success =tcp_client.SendToServer(ch, (char*)param_data.data());
			}

			mfgrabber.Start_Asynchronous_Acquisition(user_selected_output_format);

			//bytes_per_frame = mfgrabber.Get_Frame_Size();

			switch (user_selected_output_format)
			{
			case MF_Grabber::ImageStream_OutputFormat::NV12:
				ch.command = ImageStream_TCPConstants::Commands::update_image_dataNV12;
				break;
			case MF_Grabber::ImageStream_OutputFormat::H264:
				ch.command = ImageStream_TCPConstants::Commands::update_image_dataH264;
				break;
			case MF_Grabber::ImageStream_OutputFormat::MJPG:
				ch.command = ImageStream_TCPConstants::Commands::update_image_dataMJPG;
				break;
			default:
				return EXIT_FAILURE;
				break;
			}
			
			//std::vector<XMFLOAT3> image_data(width*height);
			//ch.command_length = sizeof(ImageStream_TCPConstants::pixel_b8g8r8a8)*mfgrabber.GetImagePixelCount();
			if (initialization_success) { initialize_TCP = false; }
		}

		else if (true) //sw_total.elapsed() >= target_millis_between_frames) //Should NOT throttle framerate this way.
		{
			sw_idle.stop();
			
			//Save elapsed and reset sw_total to start counting time against the next iteration
			this_millis_between_frames = sw_total.elapsed();
			sw_total.reset();

			if (mfgrabber.New_Asynchronous_Image_Available())
			{
				MF_Grabber::Image_For_Comm thisimage= mfgrabber.GetCurrentImageData();

				ch.command_length = thisimage.length;

				sw_image_grab.stop();

				framecount++;
				if (enable_TCP) { 
					sw_tcp.start();
					//initialize_TCP = !tcp_client.SendToServer(ch, (char*)(thisimage.imagedata->data()));
					if (!tcp_connection_good)
					{
						initialize_TCP = true;
						tcp_client.CloseConnections();
						udp_client.CloseConnections();
					}
					else
					{
						udp_client.SendCommand(ch, (char*)(thisimage.imagedata->data()));
					}
					sw_tcp.stop();
				}
				int messagetime = sw_message.elapsed();
				if (messagetime > message_millis)
				{
					//Console output was slowing down TCP comm, so moved to another thread.
					asynchronous_console(framecount, thisimage.length *8, messagetime, sw_image_grab.elapsed(), sw_tcp.elapsed(), sw_idle.elapsed());

					sw_message.reset();
					sw_image_grab.reset();
					sw_tcp.reset();
					sw_idle.reset();
					framecount = 0;
				}
			}
			else
			{
				sw_image_grab.start();
			}
		}
		else
		{
			sw_idle.start();
		}
	}
		
	return EXIT_SUCCESS;
}