#pragma once

namespace ImageStream_TCPConstants
{
	static const int TCP_Port = 21828;
	static const int UDP_Port = 21829;
	enum Commands
	{
		handshake,
		set_image_parameters,
		update_image_dataNV12,
		update_image_dataH264,
		update_image_dataMJPG
	};
};