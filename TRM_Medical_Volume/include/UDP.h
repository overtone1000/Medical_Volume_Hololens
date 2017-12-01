#pragma once

//winsock2 needs to be first. Other headers were including winsock.h instead.
#include "winsock2.h"
#include "ws2tcpip.h"
#include <thread>
#include <mutex>
#include <map>

#include "TRM_utils.h"

#pragma comment(lib, "Ws2_32.lib")

class UDP
{
public:
	UDP();
	~UDP();

	struct CommandHeader
	{
		int command; //Enum value describing the nature of the command
		long command_index; //For UDP, this can be used to iterate forward to discard unwanted late packets
		int section_index; //The index of the section of this group of packs, which all share the same "command_index"
		int section_count; //The number of sections in this group
		int section_length; //The length of this packet/section
	};

	void StartUDPListener(int port);
	void StartUDPSender(std::string IP_address, int port);
	bool Send(SOCKET socket_to_send, CommandHeader c, const char* command_data);
	bool Send_Datagram(CommandHeader c, const char* command_data);
	void Register_Command_Buffer(int command, const char** bufferptr);
	void CloseConnections();
private:
	void ListenerLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);
	void SenderLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);
	void LoopConnectedSocket(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);

	//Right now, designed to only host one server and one client
	std::thread udp_listener_thread;
	bool continue_listener_thread = true;
	SOCKET listening_socket;

	int listening_port;
	std::thread udp_sender_thread;
	bool continue_sender_thread = true;
	
	std::thread restart_thread;

	std::map<int, const char**> command_buffer_registry;

	//child class must implement this method
	virtual void HandleUDPCommand(SOCKET command_received_socket, int command, std::vector<char> data) = 0;
};