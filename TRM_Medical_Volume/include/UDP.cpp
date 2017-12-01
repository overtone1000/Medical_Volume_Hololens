#include "pch.h"
#include "UDP.h"

UDP::UDP()
{
}

UDP::~UDP()
{
	CloseConnections();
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

bool UDP::Send(SOCKET socket_to_send, CommandHeader c, const char* command_data)
{
	int iSendResult;

	//The thread safety of running this while LoopUDPSocket is running on the same socket is not yet confirmed.
	int total=0;

	iSendResult = send(socket_to_send, (char*)&c, sizeof(c), 0);
	if (iSendResult == SOCKET_ERROR) {
		TRM_utils::console("Command header send failed with error " + TRM_utils::tostring(WSAGetLastError()));
		closesocket(socket_to_send);
		WSACleanup();
		return false;
	}
	total += iSendResult;
	
	iSendResult = send(socket_to_send, command_data, c.section_length, 0);
	if (iSendResult == SOCKET_ERROR) {
		TRM_utils::console("Command data send failed with error " + TRM_utils::tostring(WSAGetLastError()));
		closesocket(socket_to_send);
		WSACleanup();
		return false;
	}
	total += iSendResult;

	//TRM_utils::debug("Command " + TRM_utils::tostring(c.command) + " of length " + TRM_utils::tostring(c.command_length) + " sent. Total data length sent = " + TRM_utils::tostring(total));
	return true;
}

bool UDP::Send_Datagram(CommandHeader c, const char* command_data)
{
	return Send(listening_socket, c, command_data);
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

	CommandHeader command_header;
	char* current_pointer = (char*)&command_header;
	int expected_length_remaining = sizeof(CommandHeader);
	std::vector<char> command_data;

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

						//Clear command_data
						command_data.clear();

						if (command_header.section_length > 0)
						{
							//If data is expected, resize the vector.
							command_data.resize(command_header.section_length);
							//Set current_pointer and expected_length_remaining
							if (command_buffer_registry.count(command_header.command)>0)
							{
								current_pointer = (char*)*(command_buffer_registry[command_header.command]);
							}
							else
							{
								current_pointer = command_data.data();
							}
							expected_length_remaining = command_data.size();
						}
						else
						{
							//If the command contains no data, handle the command and flip back to await another command header
							command_header_received = false;
							HandleUDPCommand(Socket_To_Loop, command_header.command, command_data);
							current_pointer = (char*)&command_header;
							expected_length_remaining = sizeof(CommandHeader);
						}
					}
					else
					{
						//TRM_utils::console("Received all expected command data.");
						HandleUDPCommand(Socket_To_Loop, command_header.command, command_data);
						//Prepare for a new command header
						current_pointer = (char*)&command_header;
						expected_length_remaining = sizeof(CommandHeader);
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

