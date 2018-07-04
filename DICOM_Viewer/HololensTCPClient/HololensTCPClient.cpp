// HololensTCPClient.cpp : Defines the entry point for the console application.


#include <iostream>
#include "HoloLensCoordinator\HoloLens_Coordinator.h"

HoloLens_Coordinator coordinator;

int main(int argc, char* argv[])
{
	//argv[0] is always the program name
	//argv[1] should be the IP address of the hololens

	if (argc < 2)
	{
		TRM::Output::console("Incorrect usage. An argument is expected.");
		TRM::Output::console("Please supply the Hololens IP address.");
		return EXIT_FAILURE;
	}
	if (argc > 2)
	{
		TRM::Output::console("Incorrect usage. Only one argument is expected.");
		TRM::Output::console("Please supply only the Hololens IP address.");
		return EXIT_FAILURE;
	}

	int init = coordinator.ConsoleInitialization();
	if (init != 0)
	{
		return init;
	}

	return coordinator.StreamImage_Loop(argv[1]);
}