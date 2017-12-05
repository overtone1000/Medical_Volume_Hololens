#include "pch.h"
#include "UDP.h"

const int UDP::datagram_size_limit = 65507;

UDP::UDP()
{
	datagram_send_buffer = new char[datagram_size_limit]; //datagram size limit imposed by IPv4 protocol
	datagram_receive_buffer = new char[datagram_size_limit]; //datagram size limit imposed by IPv4 protocol
}

UDP::~UDP()
{
	CloseConnections();
	if (datagram_send_buffer)
	{
		delete[] datagram_send_buffer;
	}
	if (datagram_receive_buffer)
	{
		delete[] datagram_receive_buffer;
	}
}

void UDP::StartUDPListener(int port)
{
	TRM_utils::debug("Starting UDP server.");
	continue_listener_thread = false;

	if (udp_listener_thread.joinable())
	{
		TRM_utils::debug("Joining previous server thread.");
		udp_listener_thread.join();
		TRM_utils::debug("Previous thread joined.");
	}

	WSADATA wsaData;

	int iResult;

	// Initialize Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM_utils::console("WSAStartup failed with error " + TRM_utils::tostring(iResult));
		return;
	}

	sockaddr_in serveraddr;

	ZeroMemory(&serveraddr, sizeof(serveraddr));
	serveraddr.sin_family = AF_INET;
	serveraddr.sin_addr.s_addr = INADDR_ANY;
	serveraddr.sin_port = htons(port);

	SOCKET ListenSocket = INVALID_SOCKET;

	// Create a SOCKET for the server to listen for client connections
	ListenSocket = socket(AF_INET,SOCK_DGRAM,0);
	
	if (ListenSocket == INVALID_SOCKET) {
		TRM_utils::console("Error at socket(): %ld\n" + TRM_utils::tostring(WSAGetLastError()));
		WSACleanup();
		return;
	}

	// Setup the UDP listening socket
	iResult = bind(ListenSocket, (sockaddr*)&serveraddr, sizeof(serveraddr));
	if (iResult == SOCKET_ERROR) {
		TRM_utils::console("bind failed with error with error " + TRM_utils::tostring(WSAGetLastError()));
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}

	//is this only for UDP?
	/*
	if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR) {
		TRM_utils::console("Listen failed with error " + TRM_utils::tostring(WSAGetLastError()));
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}
	*/

	listening_port = port;

	continue_listener_thread = true;
	
	udp_listener_thread = std::thread(&UDP::ListenerLoop, this, ListenSocket, serveraddr, &continue_listener_thread); //This is how a non-static member function of an instance must be called
	if (!SetThreadPriority(udp_listener_thread.native_handle(), THREAD_PRIORITY_ABOVE_NORMAL))
	{
		TRM_utils::debug("Could not set thread priority.");
	}
}

void UDP::StartUDPSender(std::string IP_address, int port)
{
	continue_sender_thread = false;

	if (udp_sender_thread.joinable())
	{
		udp_sender_thread.join();
	}

	WSADATA wsaData;

	int iResult;

	// Initialize Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM_utils::console("WSAStartup failed with error " + TRM_utils::tostring(iResult));
		return;
	}

	sockaddr_in si_other;
	ZeroMemory(&si_other, sizeof(si_other));
	si_other.sin_family = AF_INET;
	si_other.sin_port = htons(port);
	inet_pton(AF_INET, IP_address.c_str(), &(si_other.sin_addr.S_un.S_addr));

	SOCKET ConnectSocket = INVALID_SOCKET;

	// Create a SOCKET for connecting to server
	ConnectSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

	if (ConnectSocket == INVALID_SOCKET) {
		TRM_utils::console("getaddrinfo failed with error " + TRM_utils::tostring(WSAGetLastError()));
		WSACleanup();
		return;
	}

	continue_sender_thread = true;

	listening_socket = ConnectSocket;

	udp_sender_thread = std::thread(&UDP::SenderLoop, this, ConnectSocket, si_other, &continue_sender_thread); //This is how a non-static member function of an instance must be called
}

bool UDP::SendDatagram(SOCKET socket_to_send, sockaddr_in sockadd, UDPHeader c, const char* command_data)
{
	int iSendResult;

	//The thread safety of running this while LoopUDPSocket is running on the same socket is not yet confirmed.
	int total=0;

	int datagram_size = sizeof(UDPHeader) + c.section_length;
	memcpy(datagram_send_buffer, &c, sizeof(UDPHeader));
	memcpy(datagram_send_buffer+ sizeof(UDPHeader), command_data, c.section_length);

	iSendResult = sendto(socket_to_send,
		datagram_send_buffer,
		datagram_size,
		0,
		(struct sockaddr *) &sockadd,
		sizeof(sockaddr_in));

	if (iSendResult == SOCKET_ERROR) {
		TRM_utils::console("Datagram send failed with error " + TRM_utils::tostring(WSAGetLastError()));
		closesocket(socket_to_send);
		WSACleanup();
		return false;
	}
	total += iSendResult;

	return true;
}

void UDP::ProcessDatagram(SOCKET datagram_received_socket, UDPHeader header, const char * data)
{
	DatagramQueue* q = &(command_queues[header.command]);
	DatagramAggregate* a = q->ProcessDatagram(header, data);
	if (a)
	{
		HandleUDPCommand(datagram_received_socket, a->command, a->aggregate_data, a->data_length);
	}
}

bool UDP::SendCommand(TCP::CommandHeader c, const char* command_data)
{
	UDPHeader h;
	h.command = c.command;
	h.command_index = command_indices[h.command];
	command_indices[h.command] = h.command_index + 1; //Iterate to the next index for next time
	h.command_length = c.command_length;
	h.section_count = c.command_length / datagram_size_limit+1;
	char* current_pointer = (char*)command_data;
	h.section_start_position = 0;
	int remaining;
	for (h.section_index = 0; h.section_index < h.section_count; h.section_index++)
	{
		remaining = c.command_length - (current_pointer - command_data);
		if (remaining < datagram_size_limit)
		{
			h.section_length = remaining;
		}
		else
		{
			h.section_length = datagram_size_limit;
		}

		if (!SendDatagram(listening_socket, listening_sockaddr_in, h, current_pointer))
		{
			return false;
		}

		h.section_start_position += h.section_length;
	}
	return true;
}

void UDP::Register_Command_Buffer(int command, const char ** bufferptr)
{
	command_buffer_registry[command] = bufferptr;
}

void UDP::CloseConnections()
{
	continue_listener_thread = false;
	continue_sender_thread = false;

	if (udp_listener_thread.joinable())
	{
		udp_listener_thread.join();
	}

	if (udp_sender_thread.joinable())
	{
		udp_sender_thread.join();
	}
}

void UDP::ListenerLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool)
{
	LoopConnectedSocket(Socket_To_Loop, sockadd, breakbool);

	int iResult;

	TRM_utils::console("Exiting UDP loop.");
	iResult = shutdown(Socket_To_Loop, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		TRM_utils::console("shutdown failed with error " + TRM_utils::tostring(WSAGetLastError()));
	}
	closesocket(Socket_To_Loop);
	WSACleanup();

	TRM_utils::console("Restarting server.");
	if (restart_thread.joinable())
	{
		TRM_utils::debug("Joining restart thread.");
		restart_thread.join();
		TRM_utils::debug("Restart thread joined.");
	}
	restart_thread = std::thread(&UDP::StartUDPListener, this, listening_port); //This is how a non-static member function of an instance must be called
}

void UDP::SenderLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool)
{
	//Don't poll if it's a client. Just loop.
	LoopConnectedSocket(Socket_To_Loop, sockadd, breakbool);

	int iResult;

	TRM_utils::console("Exiting UDP loop.");
	iResult = shutdown(Socket_To_Loop, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		TRM_utils::console("shutdown failed with error " + TRM_utils::tostring(WSAGetLastError()));
	}
	closesocket(Socket_To_Loop);
	WSACleanup();
}

void UDP::LoopConnectedSocket(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool)
{
	//If here, the connection has been made

	TRM_utils::debug("Starting connected socket loop.");

	UDPHeader command_header;

	char* current_pointer = (char*)&command_header;
	int expected_length_remaining = sizeof(UDPHeader);

	bool command_header_received = false;

	TRM_utils::console("Client socket is " + TRM_utils::tostring(Socket_To_Loop));

	int iResult;

	bool keep_connection = true;

	fd_set fds;

	timeval timeout;
	timeout.tv_usec = 0;
	timeout.tv_sec = 0;

	int socketaddresssize = sizeof(sockadd);

	// Receive until the peer shuts down the connection
	while (keep_connection)
	{
		if (!*breakbool) { return; }
		int selectres;
		FD_ZERO(&fds);
		FD_SET(Socket_To_Loop, &fds);
		selectres = select(0, &fds, nullptr, nullptr, &timeout);
		if (selectres == SOCKET_ERROR)
		{
			TRM_utils::console("Select failed with error " + TRM_utils::tostring(WSAGetLastError()));
			keep_connection = false;
		}
		//else if (selectres == 0)
		//{
			//TRM_utils::console("No sockets requiring debuffering.");
		//}
		else if (selectres >= 0)
		{
			iResult = recvfrom(Socket_To_Loop, current_pointer, expected_length_remaining, 0, (sockaddr*)&sockadd, &socketaddresssize);

			if (iResult > 0) {
				
				current_pointer += iResult;
				expected_length_remaining -= iResult;
				if (expected_length_remaining <= 0)
				{
					command_header_received = !command_header_received;
					if (command_header_received)
					{
						//TRM_utils::console("Received command " + TRM_utils::tostring(command_header.command));
						//TRM_utils::console("Expected length " + TRM_utils::tostring(command_header.command_length));

						if (command_header.section_length > 0)
						{
							if (command_buffer_registry.count(command_header.command)>0)
							{
								current_pointer = (char*)*(command_buffer_registry[command_header.command]);
							}
							else
							{
								current_pointer = datagram_receive_buffer;
							}
							expected_length_remaining = command_header.section_length;
						}
						else
						{
							//If the command contains no data, handle the command and flip back to await another command header
							command_header_received = false;
							ProcessDatagram(Socket_To_Loop, command_header, datagram_receive_buffer);
							current_pointer = (char*)&command_header;
							expected_length_remaining = sizeof(UDPHeader);
						}
					}
					else
					{
						//TRM_utils::console("Received all expected command data.");
						ProcessDatagram(Socket_To_Loop, command_header, datagram_receive_buffer);
						//Prepare for a new command header
						current_pointer = (char*)&command_header;
						expected_length_remaining = sizeof(UDPHeader);
					}
				}
			}

			else
			{
				keep_connection = false;
				if (iResult == 0) 
				{ 
					TRM_utils::debug("Client closed connection."); 
				}
				else
				{
					TRM_utils::console("recv failed with error " + TRM_utils::tostring(WSAGetLastError()));
				}
			}
		}
	}
	TRM_utils::debug("Leaving connected socket loop.");

}

