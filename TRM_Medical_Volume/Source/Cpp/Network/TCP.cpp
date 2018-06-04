#include "..\Network\TCP.h"

TCP::TCP()
{
}

TCP::~TCP()
{
	CloseConnections();
}

void TCP::StartTCPServer(int port)
{
	TRM::Output::debug("Starting TCP server.");
	continue_server_thread = false;

	if (tcp_server_thread.joinable())
	{
		TRM::Output::debug("Joining previous server thread.");
		tcp_server_thread.join();
		TRM::Output::debug("Previous thread joined.");
	}

	WSADATA wsaData;

	int iResult;

	// Initialize_Components Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM::Output::console("WSAStartup failed with error " + TRM::Strings::tostring(iResult));
		return;
	}

	struct addrinfo *result = NULL, *ptr = NULL, hints;

	ZeroMemory(&hints, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;
	hints.ai_flags = AI_PASSIVE;

	// Resolve the local address and TCP_Port to be used by the server
	std::string port_str = TRM::Strings::tostring(port);
	PCSTR port_pcstr = port_str.c_str();

	iResult = getaddrinfo(NULL, port_pcstr, &hints, &result);
	if (iResult != 0) {
		TRM::Output::console("getaddrinfo failed with error " + TRM::Strings::tostring(iResult));
		WSACleanup();
		return;
	}

	SOCKET ListenSocket = INVALID_SOCKET;

	// Create a SOCKET for the server to listen for client connections
	ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);

	if (ListenSocket == INVALID_SOCKET) {
		TRM::Output::console("Error at socket(): %ld\n" + TRM::Strings::tostring(WSAGetLastError()));
		freeaddrinfo(result);
		WSACleanup();
		return;
	}

	// Setup the TCP listening socket
	iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);
	if (iResult == SOCKET_ERROR) {
		TRM::Output::console("bind failed with error with error " + TRM::Strings::tostring(WSAGetLastError()));
		freeaddrinfo(result);
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}

	freeaddrinfo(result);

	if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR) {
		TRM::Output::console("Listen failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}

	server_port = port;

	continue_server_thread = true;
	
	tcp_server_thread = std::thread(&TCP::ServerLoop, this, ListenSocket, &continue_server_thread); //This is how a non-static member function of an instance must be called
	if (!SetThreadPriority(tcp_server_thread.native_handle(), THREAD_PRIORITY_ABOVE_NORMAL))
	{
		TRM::Output::debug("Could not set thread priority.");
	}
}

void TCP::StartTCPClient(std::string IP_address, int port)
{
	continue_client_thread = false;

	if (tcp_client_thread.joinable())
	{
		TRM::Output::console("Closing previous TCP thread.");
		tcp_client_thread.join();
	}

	WSADATA wsaData;

	int iResult;

	// Initialize_Components Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM::Output::console("WSAStartup failed with error " + TRM::Strings::tostring(iResult));
		return;
	}

	struct addrinfo *result = NULL,
		*ptr = NULL,
		hints;

	ZeroMemory(&hints, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	std::string port_str = TRM::Strings::tostring(port);
	PCSTR port_cstr = port_str.c_str();

	// Resolve the server address and TCP_Port
	TRM::Output::console("Resolving server address " + IP_address + " and TCP port " + port_cstr);
	iResult = getaddrinfo(IP_address.c_str(), port_cstr, &hints, &result);
	if (iResult != 0) {
		TRM::Output::console("getaddrinfo failed with error " + TRM::Strings::tostring(iResult));
		WSACleanup();
		return;
	}

	SOCKET ConnectSocket = INVALID_SOCKET;

	// Attempt to connect to the first address returned by
	// the call to getaddrinfo
	ptr = result;

	// Create a SOCKET for connecting to server
	TRM::Output::console("Creating socket.");
	ConnectSocket = socket(ptr->ai_family, ptr->ai_socktype,
		ptr->ai_protocol);

	if (ConnectSocket == INVALID_SOCKET) {
		TRM::Output::console("getaddrinfo failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		freeaddrinfo(result);
		WSACleanup();
		return;
	}

	//Set the socket to nonblocking
	unsigned long nonblocking = 1;
	ioctlsocket(ConnectSocket, FIONBIO, &nonblocking);

	// Connect to server.
	TRM::Output::console("Connecting to server.");
	TRM::Time::stopwatch connection_timeout;
	connect(ConnectSocket, ptr->ai_addr, (int)ptr->ai_addrlen);
	connection_timeout.start();
	while (connection_timeout.elapsed() <= 5000)//5 second timeout
	{
		std::this_thread::yield();
	}

	//Get the status of the socket after the timeout period
	int error = 0;
	socklen_t len = sizeof(error);
	int retval = getsockopt(ConnectSocket, SOL_SOCKET, SO_ERROR, (char*)&error, &len);

	if (retval != 0)
	{
		TRM::Output::console("Couldn't get socket status: " + TRM::Strings::tostring(retval));
		WSACleanup();
		return;
	}
	if (error != 0)
	{
		TRM::Output::console("Socket error. Couldn't connect. Error: " + TRM::Strings::tostring(retval));
		WSACleanup();
		return;
	}

	//Set the socket back to blocking
	unsigned long blocking = 0;
	ioctlsocket(ConnectSocket, FIONBIO, &blocking);

	// Should really try the next address returned by getaddrinfo
	// if the connect call failed
	// But for this simple example we just free the resources
	// returned by getaddrinfo and print an error message

	freeaddrinfo(result);

	if (ConnectSocket == INVALID_SOCKET) {
		TRM::Output::console("getaddrinfo failed with error " + TRM::Strings::tostring("Unable to connect to server!\n"));
		WSACleanup();
		return;
	}

	continue_client_thread = true;

	server_socket = ConnectSocket;

	TRM::Output::console("Starting TCP thread.");
	tcp_client_thread = std::thread(&TCP::ClientLoop, this, ConnectSocket, &continue_client_thread); //This is how a non-static member function of an instance must be called
}

bool TCP::Send(SOCKET socket_to_send, CommandHeader c, const char* command_data)
{
	int iSendResult;

	//The thread safety of running this while LoopTCPSocket is running on the same socket is not yet confirmed.
	int total=0;

	iSendResult = send(socket_to_send, (char*)&c, sizeof(c), 0);
	if (iSendResult == SOCKET_ERROR) {
		TRM::Output::console("Command header send failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		closesocket(socket_to_send);
		WSACleanup();
		return false;
	}
	total += iSendResult;
	
	if (c.command_length > 0)
	{
		iSendResult = send(socket_to_send, command_data, c.command_length, 0);
		if (iSendResult == SOCKET_ERROR) {
			TRM::Output::console("Command data send failed with error " + TRM::Strings::tostring(WSAGetLastError()));
			closesocket(socket_to_send);
			WSACleanup();
			return false;
		}
	}
	total += iSendResult;

	//TRM::Output::debug("Command " + TRM::Strings::tostring(c.command) + " of length " + TRM::Strings::tostring(c.command_length) + " sent. Total data length sent = " + TRM::Strings::tostring(total));
	return true;
}

bool TCP::SendToServer(CommandHeader c, const char* command_data)
{
	return Send(server_socket, c, command_data);
}

void TCP::Register_Command_Buffer(int command, const char ** bufferptr)
{
	command_buffer_registry[command] = bufferptr;
}

void TCP::CloseConnections()
{
	continue_server_thread = false;
	continue_client_thread = false;

	if (tcp_server_thread.joinable())
	{
		tcp_server_thread.join();
	}

	if (tcp_client_thread.joinable())
	{
		tcp_client_thread.join();
	}
}

void TCP::ServerLoop(SOCKET Socket_To_Loop, bool* breakbool)
{
	PollSocket(Socket_To_Loop,breakbool);

	int iResult;

	TRM::Output::console("Exiting TCP loop.");
	iResult = shutdown(Socket_To_Loop, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		TRM::Output::console("shutdown failed with error " + TRM::Strings::tostring(WSAGetLastError()));
	}
	closesocket(Socket_To_Loop);
	WSACleanup();

	TRM::Output::console("Restarting server.");
	if (restart_thread.joinable())
	{
		TRM::Output::debug("Joining restart thread.");
		restart_thread.join();
		TRM::Output::debug("Restart thread joined.");
	}
	restart_thread = std::thread(&TCP::StartTCPServer, this, server_port); //This is how a non-static member function of an instance must be called
}

void TCP::ClientLoop(SOCKET Socket_To_Loop, bool* breakbool)
{
	//Don't poll if it's a client. Just loop.
	LoopConnectedSocket(Socket_To_Loop,breakbool);

	int iResult;

	TRM::Output::console("Exiting TCP loop.");
	iResult = shutdown(Socket_To_Loop, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		TRM::Output::console("shutdown failed with error " + TRM::Strings::tostring(WSAGetLastError()));
	}
	closesocket(Socket_To_Loop);
	WSACleanup();
}

void TCP::PollSocket(SOCKET Socket_To_Loop, bool* breakbool)
{
	TRM::Output::console("Starting TCP poll loop.");

	bool continue_loop = true;
	
	while (continue_loop)
	{
		if (!*breakbool) { return; }
		if (Socket_To_Loop != NULL)
		{
			int iResult;
			SOCKET ClientSocket;
			ClientSocket = INVALID_SOCKET;

			// Accept a client socket
			TRM::Output::console("Awaiting client TCP connection.");
			ClientSocket = accept(Socket_To_Loop, NULL, NULL);
			if (ClientSocket == INVALID_SOCKET) {
				TRM::Output::console("accept failed with error " + TRM::Strings::tostring(WSAGetLastError()));
				closesocket(Socket_To_Loop);
				WSACleanup();
				continue_loop = false;
			}
			else
			{
				LoopConnectedSocket(ClientSocket,breakbool);
			}
		}
	}

	TRM::Output::debug("Poll loop finished.");
}

void TCP::LoopConnectedSocket(SOCKET Socket_To_Loop, bool* breakbool)
{
	//If here, the connection has been made

	TRM::Output::debug("Starting connected socket loop.");

	CommandHeader command_header;
	char* current_pointer = (char*)&command_header;
	int expected_length_remaining = sizeof(CommandHeader);
	std::vector<char> command_data;

	bool command_header_received = false;

	TRM::Output::console("Client socket is " + TRM::Strings::tostring(Socket_To_Loop));

	int iResult;

	bool keep_connection = true;

	fd_set fds;

	timeval timeout;
	timeout.tv_usec = 0;
	timeout.tv_sec = 0;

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
			TRM::Output::console("Select failed with error " + TRM::Strings::tostring(WSAGetLastError()));
			keep_connection = false;
		}
		//else if (selectres == 0)
		//{
			//TRM::Output::console("No sockets requiring debuffering.");
		//}
		else if (selectres >= 0)
		{
			iResult = recv(Socket_To_Loop, current_pointer, expected_length_remaining, 0);

			if (iResult > 0) {
				
				current_pointer += iResult;
				expected_length_remaining -= iResult;
				if (expected_length_remaining <= 0)
				{
					command_header_received = !command_header_received;
					if (command_header_received)
					{
						//TRM::Output::console("Received command " + TRM::Strings::tostring(command_header.command));
						//TRM::Output::console("Expected length " + TRM::Strings::tostring(command_header.command_length));

						//Clear command_data
						command_data.clear();

						if (command_header.command_length > 0)
						{
							//If data is expected, resize the vector.
							command_data.resize(command_header.command_length);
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
							HandleTCPCommand(Socket_To_Loop, command_header.command, command_data);
							current_pointer = (char*)&command_header;
							expected_length_remaining = sizeof(CommandHeader);
						}
					}
					else
					{
						//TRM::Output::console("Received all expected command data.");
						HandleTCPCommand(Socket_To_Loop, command_header.command, command_data);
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
					TRM::Output::debug("Client closed connection."); 
				}
				else
				{
					TRM::Output::console("recv failed with error " + TRM::Strings::tostring(WSAGetLastError()));
				}
			}
		}
	}
	TRM::Output::debug("Leaving connected socket loop.");

}

