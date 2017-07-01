#pragma once

//winsock2 needs to be first. Other headers were including winsock.h instead.
#include "winsock2.h"
#include "ws2tcpip.h"
#include <thread>
#include <mutex>
#include <map>

#include "TRM_utils.h"

#pragma comment(lib, "Ws2_32.lib")

class TCP
{
public:
	TCP();
	~TCP();

	struct CommandHeader
	{
		int command;
		int command_length;
	};

	void StartTCPServer(int port);
	void StartTCPClient(std::string IP_address, int port);
	bool Send(SOCKET socket_to_send, CommandHeader c, const char* command_data);
	bool SendToServer(CommandHeader c, const char* command_data);
	void Register_Command_Buffer(int command, const char** bufferptr);
	void CloseConnections();
private:
	void ServerLoop(SOCKET Socket_To_Loop, bool* breakbool);
	void ClientLoop(SOCKET Socket_To_Loop, bool* breakbool);
	void PollSocket(SOCKET Socket_To_Loop, bool* breakbool);
	void LoopConnectedSocket(SOCKET Socket_To_Loop, bool* breakbool);

	//Right now, designed to only host one server and one client
	std::thread tcp_server_thread;
	bool continue_server_thread = true;
	SOCKET server_socket;

	int server_port;
	std::thread tcp_client_thread;
	bool continue_client_thread = true;
	
	std::thread restart_thread;

	std::map<int, const char**> command_buffer_registry;

	//child class must implement this method
	virtual void HandleTCPCommand(SOCKET command_received_socket, int command, std::vector<char> data)
	{
		TRM_utils::debug("HandleTCPCommand not appropriately overridden.");
		TRM_utils::debug("Command: " + TRM_utils::tostring(command));
		return;
	}

	CommandHeader command_header;
	char* current_pointer=(char*)&command_header;
	int expected_length_remaining = sizeof(CommandHeader);
	std::vector<char> command_data;

	bool command_header_received = false;
};