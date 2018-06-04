#include "..\Network\UDP.h"

const int UDP::datagram_size_limit = 65507;

UDP::UDP()
{
	datagram_send_buffer = new char[datagram_size_limit]; //datagram size limit imposed by IPv4 protocol
	//datagram_receive_buffer = new char[datagram_size_limit]; //datagram size limit imposed by IPv4 protocol
}

UDP::~UDP()
{
	CloseConnections();
	if (datagram_send_buffer)
	{
		delete[] datagram_send_buffer;
	}
	//if (datagram_receive_buffer)
	//{
	//	delete[] datagram_receive_buffer;
	//}
}

void UDP::StartUDPListener(int port)
{
	TRM::Output::debug("Starting UDP server.");
	continue_listener_thread = false;
	continue_handling_udp_datagrams = false;
	if (udp_listener_thread.joinable())
	{
		TRM::Output::debug("Joining previous server thread.");
		udp_listener_thread.join();
		TRM::Output::debug("Previous thread joined.");
	}
	if (udp_datagram_handler.joinable())
	{
		udp_datagram_handler.join();
	}

	Reset();

	WSADATA wsaData;

	int iResult;

	// Initialize_Components Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM::Output::console("WSAStartup failed with error " + TRM::Strings::tostring(iResult));
		return;
	}

	sockaddr_in serveraddr;

	ZeroMemory(&serveraddr, sizeof(serveraddr));
	serveraddr.sin_family = AF_INET;
	serveraddr.sin_addr.s_addr = INADDR_ANY;
	serveraddr.sin_port = htons(port);

	SOCKET ListenSocket = INVALID_SOCKET;

	// Create a SOCKET for the server to listen for client connections
	ListenSocket = socket(AF_INET, SOCK_DGRAM, 0);

	if (ListenSocket == INVALID_SOCKET) {
		TRM::Output::console("Error at socket(): %ld\n" + TRM::Strings::tostring(WSAGetLastError()));
		WSACleanup();
		return;
	}

	// Setup the UDP listening socket
	iResult = bind(ListenSocket, (sockaddr*)&serveraddr, sizeof(serveraddr));
	if (iResult == SOCKET_ERROR) {
		TRM::Output::console("bind failed with error with error " + TRM::Strings::tostring(WSAGetLastError()));
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}

	//is this only for UDP?
	/*
	if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR) {
	TRM::Output::console("Listen failed with error " + TRM::Strings::tostring(WSAGetLastError()));
	closesocket(ListenSocket);
	WSACleanup();
	return;
	}
	*/

	listening_port = port;
	int bOptVal = 262142;
	int bOptLen = sizeof(bOptVal);
	iResult = setsockopt(ListenSocket, SOL_SOCKET, SO_RCVBUF, (char *)&bOptVal, bOptLen);
	if (iResult == SOCKET_ERROR) {
		wprintf(L"setsockopt for SO_RCVBUF failed with error: %u\n", WSAGetLastError());
	}

	//need to check that setsocketopt worked

	while (!udp_datagram_queue.empty())
	{
		delete udp_datagram_queue.front();
		udp_datagram_queue.pop();
	}
	continue_handling_udp_datagrams = true;
	udp_datagram_handler = std::thread(&UDP::UDPDatagramHandlerLoop, this);

	continue_listener_thread = true;
	udp_listener_thread = std::thread(&UDP::ListenerLoop, this, ListenSocket, serveraddr, &continue_listener_thread); //This is how a non-static member function of an instance must be called
	if (!SetThreadPriority(udp_listener_thread.native_handle(), THREAD_PRIORITY_ABOVE_NORMAL))
	{
		TRM::Output::debug("Could not set thread priority.");
	}
}

void UDP::StartUDPSender(std::string IP_address, int port)
{
	continue_sender_thread = false;

	if (udp_sender_thread.joinable())
	{
		udp_sender_thread.join();
	}

	Reset();

	WSADATA wsaData;

	int iResult;

	// Initialize_Components Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM::Output::console("WSAStartup failed with error " + TRM::Strings::tostring(iResult));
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
		TRM::Output::console("getaddrinfo failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		WSACleanup();
		return;
	}

	continue_sender_thread = true;

	socket_for_sending = ConnectSocket;
	sockaddr_for_sending = si_other;

	//Probably doesn't work to listen for responses on UDP.
	//udp_sender_thread = std::thread(&UDP::SenderLoop, this, ConnectSocket, si_other, &continue_sender_thread); //This is how a non-static member function of an instance must be called
}

bool UDP::SendDatagram(SOCKET socket_to_send, sockaddr_in sockadd, UDPHeader c, const char* command_data)
{
	int iSendResult;

	//The thread safety of running this while LoopUDPSocket is running on the same socket is not yet confirmed.
	int total = 0;

	int datagram_size = sizeof(UDPHeader) + c.section_length;
	memcpy(datagram_send_buffer, &c, sizeof(UDPHeader));
	memcpy(datagram_send_buffer + sizeof(UDPHeader), command_data, c.section_length);

	iSendResult = sendto(socket_to_send,
		datagram_send_buffer,
		datagram_size,
		0,
		(struct sockaddr *) &sockadd,
		sizeof(sockaddr_in));

	if (iSendResult == SOCKET_ERROR) {
		TRM::Output::console("Datagram send failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		closesocket(socket_to_send);
		WSACleanup();
		return false;
	}
	total += iSendResult;

	return true;
}

void UDP::UDPDatagramHandlerLoop()
{
	while (continue_handling_udp_datagrams)
	{
		if (udp_datagram_queue.empty())
		{
			std::this_thread::yield();
		}
		else
		{
			udp_datagram_mutex.lock();
			UDPDatagram* dg = udp_datagram_queue.front();
			udp_datagram_queue.pop();
			udp_datagram_mutex.unlock();
			DatagramQueue* dq = &(command_queues[dg->header->command]);
			DatagramAggregate* da = dq->ProcessDatagram(*(dg->header), dg->data);
			if (da)
			{
				HandleUDPCommand(da->command, da->aggregate_data, da->data_length);
			}
			delete dg;
		}
	}
}

bool UDP::SendCommand(TCP::CommandHeader c, const char* command_data)
{
	UDPHeader h;

	int data_size_limit = datagram_size_limit - sizeof(UDPHeader);
	h.command = c.command;
	h.command_index = command_indices[h.command];
	command_indices[h.command] = h.command_index + 1; //Iterate to the next index for next time
	h.command_length = c.command_length;
	h.section_count = c.command_length / data_size_limit + 1;
	char* current_pointer = (char*)command_data;
	h.section_start_position = 0;
	int remaining;
	for (h.section_index = 0; h.section_index < h.section_count; h.section_index++)
	{
		remaining = c.command_length - (current_pointer - command_data);
		if (remaining < data_size_limit)
		{
			h.section_length = remaining;
		}
		else
		{
			h.section_length = data_size_limit;
		}

		if (!SendDatagram(socket_for_sending, sockaddr_for_sending, h, current_pointer))
		{
			return false;
		}

		h.section_start_position += h.section_length;
		current_pointer += h.section_length;
	}
	return true;
}

void UDP::Register_Command_Buffer(int command, const char ** bufferptr)
{
	command_buffer_registry[command] = bufferptr;
}

void UDP::Reset()
{
	for (auto it = command_queues.begin(); it != command_queues.end(); it++)
	{
		it->second.Reset();
	}
	for (auto it = command_indices.begin(); it != command_indices.end(); it++)
	{
		it->second = 0;
	}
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

	TRM::Output::console("Exiting UDP loop.");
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
	restart_thread = std::thread(&UDP::StartUDPListener, this, listening_port); //This is how a non-static member function of an instance must be called
}

void UDP::SenderLoop(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool)
{
	//Don't poll if it's a client. Just loop.
	LoopConnectedSocket(Socket_To_Loop, sockadd, breakbool);

	int iResult;

	TRM::Output::console("Exiting UDP loop.");
	iResult = shutdown(Socket_To_Loop, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		TRM::Output::console("shutdown failed with error " + TRM::Strings::tostring(WSAGetLastError()));
	}
	closesocket(Socket_To_Loop);
	WSACleanup();
}

void UDP::LoopConnectedSocket(SOCKET Socket_To_Loop, sockaddr_in sockadd, bool* breakbool)
{
	//If here, the connection has been made

	TRM::Output::debug("Starting connected socket loop.");

	bool command_header_received = false;

	TRM::Output::console("Client socket is " + TRM::Strings::tostring(Socket_To_Loop));

	int iResult;

	bool keep_connection = true;

	fd_set fds;

	timeval timeout;
	timeout.tv_usec = 0;
	timeout.tv_sec = 0;

	int socketaddresssize = sizeof(sockadd);

	UDPDatagram* dg=new UDPDatagram;

	// Receive until the peer shuts down the connection
	while (keep_connection)
	{
		if (!*breakbool) { return; }

		iResult = recvfrom(Socket_To_Loop, dg->datagram_contents, datagram_size_limit, 0, (sockaddr*)&sockadd, &socketaddresssize);

		if (iResult == SOCKET_ERROR)
		{
			delete dg;
			keep_connection = false;
			TRM::Output::console("recvfrom failed with error " + TRM::Strings::tostring(WSAGetLastError()));
		}
		else if (iResult > 0)
		{
			//setsockopt(Socket_To_Loop, , SO_RCVBUF, , );
			//should also probably increase the size of the winsock buffer
			//need to put a memcpy here; the datagram_receive_buffer won't be available for the next go around, as it is needed by this thread
			
			dg->socket_to_send = Socket_To_Loop;
			//memcpy(dg->datagram_contents,datagram_receive_buffer,datagram_size_limit); //The header is immediately followed by the data, 
			udp_datagram_mutex.lock();
			udp_datagram_queue.push(dg);
			udp_datagram_mutex.unlock();

			dg = new UDPDatagram;
		}
	}
}

