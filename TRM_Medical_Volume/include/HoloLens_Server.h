#pragma once


#include "DXMathHelper.h"
#include "MF_Grabber.h"
#include "thread"
#include "TCP.h"
#include "UDP.h"
#include "ImageStream_TCPConstants2.h"
#include "chrono"

class HoloLens_Coordinator
{
	std::thread tcp_maintainer;
	bool continue_tcp = false;
	bool tcp_connection_good = false;

public:
	void main_TCP_maintain(TCP* connection);
	void asynchronous_TCP_maintain(TCP* connection);
public:
	MF_Grabber mfg;
};