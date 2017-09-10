#pragma once

namespace ImageStream_TCPConstants
{
	static const int port = 21828;
	enum Commands
	{
		set_image_parameters,
		update_image_dataNV12,
		update_image_dataH264,
		update_image_dataMJPG
	};
};