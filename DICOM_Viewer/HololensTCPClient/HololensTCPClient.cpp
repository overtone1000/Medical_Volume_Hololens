// HololensTCPClient.cpp : Defines the entry point for the console application.

#include "stdafx.h"
#include "DXMathHelper.h"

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
	
	TCP tcp_client;

	tcp_client.StartTCPClient(argv[1], ImageStream_TCPConstants::port);

	int width = 50;
	int height = 100;

	TCP::CommandHeader ch;
	ch.command = ImageStream_TCPConstants::Commands::set_image_parameters;
	std::vector<int> param_data(2);
	ch.command_length = sizeof(int)*param_data.size();
	param_data[0] = width;
	param_data[1] = height;

	tcp_client.SendToServer(ch, (char*)param_data.data());

	ch.command = ImageStream_TCPConstants::Commands::update_image_data;
	std::vector<XMFLOAT3> image_data(width*height);
	ch.command_length = sizeof(XMFLOAT3)*image_data.size();

	int current_n=0;
	int current_color=0;

	bool continue_loop = true;

	int millis_between_frames = 1000 / 60; //60 fps
	TRM_utils::stopwatch sw;
	sw.start();

	while (continue_loop)
	{
		if (sw.elapsed() >= millis_between_frames)
		{
			image_data[current_n] = XMFLOAT3();
			switch (current_color)
			{
			case 0:
				image_data[current_n].x = 1.0;
				break;
			case 1:
				image_data[current_n].y = 1.0;
				break;
			case 2:
				image_data[current_n].z = 1.0;
				break;
			}

			current_n++;
			if (current_n == image_data.size())
			{
				current_n = 0;
				current_color++;
				if (current_color >= 3)
				{
					current_color = 0;
				}
			}
			tcp_client.SendToServer(ch, (char*)image_data.data());
			sw.reset();
			sw.start();
		}
	}
		
	return EXIT_SUCCESS;
}