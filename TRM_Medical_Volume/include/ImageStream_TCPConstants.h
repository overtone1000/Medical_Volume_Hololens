#pragma once

namespace ImageStream_TCPConstants
{
	static const int port = 21828;
	enum Commands
	{
		set_image_parameters,
		update_image_dataB8G8R8X8,
		update_image_dataNV12
	};
	struct pixel_b8g8r8a8
	{
		unsigned char b;
		unsigned char g;
		unsigned char r;
		unsigned char a;
		pixel_b8g8r8a8()
		{
			a = 0;
			r = 0;
			g = 0;
			b = 0;
		}
		pixel_b8g8r8a8(unsigned char r, unsigned char g, unsigned char b)
		{
			this->a = 1.0;
			this->r = r;
			this->g = g;
			this->b = b;
		}
	};
};