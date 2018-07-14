#include "HoloLens_Coordinator.h"

void HoloLens_Coordinator::main_maintain(TCP * connection)
{
	using namespace std::literals::chrono_literals;
	TCP::CommandHeader ch;
	ch.command = ImageStream_TCPConstants::Commands::handshake;
	ch.command_length = 0;

	while (continue_tcp)
	{
		tcp_connection_good = connection->SendToServer(ch, nullptr);
		continue_tcp = tcp_connection_good;
		std::this_thread::sleep_for(5s);
	}
}

void HoloLens_Coordinator::asynchronous_maintain(TCP * connection)
{
	continue_tcp = false;
	if (tcp_maintainer.joinable())
	{
		tcp_maintainer.join();
	}
	continue_tcp = true;
	tcp_connection_good = true;
	tcp_maintainer = std::thread(&HoloLens_Coordinator::main_maintain, this, connection);
}

int HoloLens_Coordinator::ConsoleInitialization()
{
	if (!mfg.FindDevices())
	{
		return EXIT_FAILURE;
	}
	mfg.EnumerateVideoDevicesToConsole();

	int device_index;
	std::cout << "\n";
	std::cout << "Select a video source: ";
	std::cin >> device_index;

	if (!mfg.InitializeDevice(device_index))
	{
		return EXIT_FAILURE;
	}

	std::cout << "\n";
	mfg.EnumerateDeviceStreamsToConsole();

	int stream_index;
	std::cout << "Select a device stream: ";
	std::cin >> stream_index;

	mfg.SetScaleRatio(scale_ratio);

	int user_selected_output_format_int;
	std::cout << "\n";

	std::cout << MF_Grabber::ImageStream_OutputFormat::NV12 << ". " << TRM::Strings::utf8_encode(MF_Grabber::CompressionFormat(MF_Grabber::ImageStream_OutputFormat::NV12)) << "\n";
	std::cout << MF_Grabber::ImageStream_OutputFormat::H264 << ". " << TRM::Strings::utf8_encode(MF_Grabber::CompressionFormat(MF_Grabber::ImageStream_OutputFormat::H264)) << "\n";
	std::cout << MF_Grabber::ImageStream_OutputFormat::MJPG << ". " << TRM::Strings::utf8_encode(MF_Grabber::CompressionFormat(MF_Grabber::ImageStream_OutputFormat::MJPG)) << "\n";
	std::cout << "Select output format:";
	std::cin >> user_selected_output_format_int;
	user_selected_output_format = (MF_Grabber::ImageStream_OutputFormat)user_selected_output_format_int;

	if (!mfg.InitializeStream(stream_index)) //This needs to be called after ScaleRatio
	{
		return EXIT_FAILURE;
	}

	return 0;
}

int HoloLens_Coordinator::StreamImage_Loop(std::string IP_address)
{
	int current_n = 0;
	int current_color = 0;

	bool continue_loop = true;
	bool initialize_TCP = true;
	bool image_grab_successful;

	int target_millis_between_frames = 1000 / mfg.GetMaxFrameRate();
	if (target_millis_between_frames > 100)
	{
		target_millis_between_frames = 100;
	}
	TRM::Time::stopwatch sw_total;
	sw_total.start();

	TRM::Time::stopwatch sw_image_grab;
	TRM::Time::stopwatch sw_tcp;
	TRM::Time::stopwatch sw_idle;

	int this_millis_between_frames;

	TCP::CommandHeader ch;

	TRM::Time::stopwatch sw_message;
	sw_message.start();
	int message_millis = 5000;
	int framecount = 0;

	//Fix IP address in case it came across as a URL
	if (IP_address.substr(0, 7) == "http://")
	{
		IP_address = IP_address.substr(7, IP_address.length() - 7);
	}
	if (IP_address.substr(IP_address.length() - 1, 1) == "/")
	{
		IP_address = IP_address.substr(0, IP_address.length() - 1);
	}

	//int bytes_per_frame=0;

	while (continue_loop)
	{
		if (initialize_TCP)
		{
			tcp_client.CloseConnections();
			udp_client.CloseConnections();
			
			tcp_client.StartTCPClient(IP_address, ImageStream_TCPConstants::TCP_Port);

			ch.command = ImageStream_TCPConstants::Commands::handshake;
			ch.command_length = 0;
			bool initialization_success = false;
			initialization_success = tcp_client.SendToServer(ch, nullptr);

			if (initialization_success) 
			{ 
				mfg.Start_Asynchronous_Acquisition(user_selected_output_format);

				ch.command = ImageStream_TCPConstants::Commands::set_image_parameters;
				std::vector<int> param_data(2);
				ch.command_length = sizeof(int)*param_data.size();
				param_data[0] = mfg.GetResizedImageWidth();
				param_data[1] = mfg.GetResizedImageHeight();
				tcp_client.SendToServer(ch, (char*)param_data.data());

				asynchronous_maintain(&tcp_client);
				udp_client.StartUDPSender(IP_address, ImageStream_TCPConstants::UDP_Port);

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

				initialize_TCP = false; 
			}
		}

		else // if sw_total.elapsed() >= target_millis_between_frames) //Should NOT throttle framerate this way.
		{
			sw_idle.stop();

			//Save elapsed and reset sw_total to start counting time against the next iteration
			this_millis_between_frames = sw_total.elapsed();
			sw_total.reset();

			if (mfg.New_Asynchronous_Image_Available())
			{
				MF_Grabber::Image_For_Comm thisimage = mfg.GetCurrentImageDataAndAcquireNext();

				ch.command_length = thisimage.length;

				sw_image_grab.stop();

				framecount++;
				
				sw_tcp.start();
				//initialize_TCP = !tcp_client.SendToServer(ch, (char*)(thisimage.imagedata->data()));
				if (!tcp_connection_good)
				{
					initialize_TCP = true;
				}
				else
				{
					udp_client.SendCommand(ch, (char*)(thisimage.imagedata->data()));
				}
				sw_tcp.stop();
				
				int messagetime = sw_message.elapsed();
				if (messagetime > message_millis)
				{
					//Console output was slowing down TCP comm, so moved to another thread.
					Async_TCP_Output(framecount, thisimage.length * 8, messagetime, sw_image_grab.elapsed(), sw_tcp.elapsed(), sw_idle.elapsed());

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
	}

	return EXIT_SUCCESS;
}

void HoloLens_Coordinator::FindDevices()
{
	if (!mfg.FindDevices())
	{
		TRM::Output::debug("Find devices error.");
	}
}

void HoloLens_Coordinator::main_console(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis)
{
	std::string message =
		TRM::Strings::tostring((float)framecount*1000.0 / (float)messagetime) +
		" fps (" +
		TRM::Strings::tostring(round((float)image_grab_millis / (float)messagetime * 100)) +
		"%% grabbing image, " +
		TRM::Strings::tostring(round((float)tcp_millis / (float)messagetime * 100)) +
		"%% TCP comm, " +
		TRM::Strings::tostring(round((float)idle_millis / (float)messagetime * 100)) +
		"%% waiting)" +
		TRM::Strings::tostring(framecount*bits_per_frame / (float)messagetime / 1E3f) +
		" Mbps"
		;

	TRM::Output::console(message);
	sending_message = false;
}

void HoloLens_Coordinator::Async_TCP_Output(int framecount, int bits_per_frame, int messagetime, int image_grab_millis, int tcp_millis, int idle_millis)
{
	if (!sending_message)
	{
		if (t_console.joinable())
		{
			t_console.join();
		}
		sending_message = true;
		t_console = std::thread(&HoloLens_Coordinator::main_console, this, framecount, bits_per_frame, messagetime, image_grab_millis, tcp_millis, idle_millis);
	}
}
