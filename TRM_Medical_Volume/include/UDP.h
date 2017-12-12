#pragma once

//winsock2 needs to be first. Other headers were including winsock.h instead.
#include "winsock2.h"
#include "ws2tcpip.h"
#include <thread>
#include <mutex>
#include <map>
#include "TCP.h"
#include "TRM_utils.h"
#include "unordered_map"

#pragma comment(lib, "Ws2_32.lib")

class UDP
{
private:
	struct UDPHeader
	{
		int command; //Enum value describing the nature of the command
		long command_index; //For UDP, this can be used to iterate forward to discard unwanted late packets
		int command_length;
		int section_index; //The index of the section of this group of packs, which all share the same "command_index"
		int section_count; //The number of sections in this group
		int section_start_position;
		int section_length; //The length of this packet/section
	};

	class DatagramAggregate
	{
	public:
		int command;
		long command_index=-1;
		int data_length;
		char* aggregate_data = nullptr;
		bool* sections_received = nullptr;
		bool initialized = false;
		DatagramAggregate() {};
		~DatagramAggregate()
		{
			if (aggregate_data) {
				delete[] aggregate_data;
				aggregate_data = nullptr;
			}
			if (sections_received) { 
				delete[] sections_received; 
				sections_received = nullptr;
			}
			initialized = false;
			command_index = -1;
		}
		void Initialize(UDPHeader header)
		{
			aggregate_data = new char[header.command_length];
			sections_received = new bool[header.section_count];
			ZeroMemory(sections_received, header.section_count * sizeof(bool));
			command = header.command;
			command_index = header.command_index;
			data_length = header.command_length;
			initialized = true;
		}
		bool ProcessDatagram(UDPHeader header, const char * data) //Returns true if all sections are received
		{
			if (!initialized)
			{
				Initialize(header);
			}
			sections_received[header.section_index] = true;
			memcpy(aggregate_data + header.section_start_position, data, header.section_length);
			for (int n = 0; n < header.section_count; n++)
			{
				if (!sections_received[n])
				{
					return false;
				}
			}
			return true;
		}
	};
	struct DatagramQueue
	{
		DatagramAggregate current;
		DatagramAggregate prior;

		//returns a valid datagram aggregate pointer if the datagram completes the aggregate
		DatagramAggregate* ProcessDatagram(UDPHeader header, const char * data)
		{
			if (header.command_index > current.command_index)

			{
				prior.~DatagramAggregate();
				prior = current;
				current.Initialize(header);
				if (current.ProcessDatagram(header, data))
				{
					return &current;
				}
			}
			else if (header.command_index == current.command_index)
			{
				if (current.ProcessDatagram(header, data))
				{
					return &current;
				}
			}
			else if (header.command_index > prior.command_index)
			{
				prior.~DatagramAggregate();
				prior.Initialize(header);
				if (prior.ProcessDatagram(header, data))
				{
					return &prior;
				}
			}
			else if (header.command_index == prior.command_index)
			{
				if (prior.ProcessDatagram(header, data))
				{
					return &prior;
				}
			}
			else
			{
				TRM_utils::debug("Received expired datagram.");
			}
			//No need to dispose of the datagram. It'll be deleted when the command_index is iterated.
			return nullptr;
		}
		void Reset()
		{
			current.~DatagramAggregate();
			prior.~DatagramAggregate();
		}
	};
	std::unordered_map<int, DatagramQueue> command_queues; //Only used by receiver
	std::unordered_map<int, int> command_indices; //Only used by sender
public:
	static const int datagram_size_limit;

	UDP();
	~UDP();

	void StartUDPListener(int port);
	void StartUDPSender(std::string IP_address, int port);

	bool SendCommand(TCP::CommandHeader c, const char* command_data);
	void Register_Command_Buffer(int command, const char** bufferptr);
	void Reset();
	void CloseConnections();

private:
	char* datagram_send_buffer;
	char* datagram_receive_buffer;
	bool SendDatagram(SOCKET socket_to_send, sockaddr_in sockadd, UDPHeader c, const char* command_data);
	void ProcessDatagram(SOCKET datagram_received_socket, UDPHeader* header, const char* data);
	void ListenerLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);
	void SenderLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);
	void LoopConnectedSocket(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool);

	//Right now, designed to only host one server and one client
	std::thread udp_listener_thread;
	bool continue_listener_thread = true;
	SOCKET socket_for_sending;
	sockaddr_in sockaddr_for_sending;

	int listening_port;
	std::thread udp_sender_thread;
	bool continue_sender_thread = true;

	std::thread restart_thread;

	std::map<int, const char**> command_buffer_registry;

	//child class must implement this method
	virtual void HandleUDPCommand(SOCKET command_received_socket, int command, const char* data, int data_length)
	{
		TRM_utils::debug("HandleUDPCommand function is virtual and should be overloaded, but this placeholder function in the base class has been called. Please overload in the derived class.");
	};
};