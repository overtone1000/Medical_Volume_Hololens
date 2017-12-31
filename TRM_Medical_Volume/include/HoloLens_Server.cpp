#include "HoloLens_Server.h"

void HoloLens_Coordinator::main_TCP_maintain(TCP * connection)
{
	using namespace std::chrono_literals;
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

void HoloLens_Coordinator::asynchronous_TCP_maintain(TCP * connection)
{
	continue_tcp = false;
	if (tcp_maintainer.joinable())
	{
		tcp_maintainer.join();
	}
	continue_tcp = true;
	tcp_connection_good = true;
	tcp_maintainer = std::thread(&HoloLens_Coordinator::main_TCP_maintain, this, connection);
}
