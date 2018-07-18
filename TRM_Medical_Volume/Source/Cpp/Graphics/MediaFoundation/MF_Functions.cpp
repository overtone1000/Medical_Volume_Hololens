#include "MF_Functions.h"

bool MF_Functions::sample_to_array_compressedgeneric(std::vector<unsigned char>* databuffer, IMFSample * pSample, int* size)
{
	HRESULT hr;
	bool retval = true;

	IMFMediaBuffer* pBuffer = nullptr;

	hr = pSample->ConvertToContiguousBuffer(&pBuffer);
	if (hr != S_OK)
	{
		TRM::Output::console("Contiguous buffer conversion failed.");
		retval = false;
	}

	BYTE* rawbuffer;
	DWORD length;
	DWORD maxsize = *size;
	hr = pBuffer->Lock(&rawbuffer, &maxsize, &length);
	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't lock p2DBuffer");
		retval = false;
	}

	if (databuffer->size() <= length)
	{
		databuffer->resize(length);
	}

	*size = length;

	/*
	if (size != length)
	{
		TRM::Output::console("Size discrepancy");
	}
	*/

	databuffer->assign(rawbuffer, rawbuffer + length);

	if (pBuffer)
	{
		pBuffer->Release();
	}

	return retval;
}

bool MF_Functions::sample_to_array_uncompressedgeneric(std::vector<unsigned char>* databuffer, IMFSample* pSample, GUID sample_format, int width, int height)
{
	HRESULT hr;
	bool retval = true;

	IMFMediaBuffer* pBuffer = nullptr;

	hr = pSample->ConvertToContiguousBuffer(&pBuffer);
	if (hr != S_OK)
	{
		TRM::Output::console("Contiguous buffer conversion failed.");
		return false;
	}

	IMF2DBuffer2 * p2DBuffer;
	hr = pBuffer->QueryInterface<IMF2DBuffer2>(&p2DBuffer);
	if (hr != S_OK)
	{
		TRM::Output::console("Interface query failed.");
		retval = false;
	}
	
	BYTE* rawbuffer;
	BYTE* rawbufferdummy;
	LONG rbpitch;
	DWORD length;
	//hr = p2DBuffer->Lock2D(&rawbuffer, &rbpitch);
	hr = p2DBuffer->Lock2DSize(MF2DBuffer_LockFlags::MF2DBuffer_LockFlags_Read, &rawbuffer, &rbpitch, &rawbufferdummy, &length);

	if (hr != S_OK)
	{
		TRM::Output::console("Couldn't lock p2DBuffer");
		retval = false;
	}

	void* pDest;
	void* pSource;

	if (sample_format == MFVideoFormat_NV12 || sample_format == MFVideoFormat_YV12)
	{
		float height_factor = 1.5;
		int rowwidth = width;
		int buffersize = width*height*height_factor;
		int bufferrows = height*height_factor;
		
		if (databuffer->size() != buffersize)
		{
			databuffer->resize(buffersize);
		}

		for (int y = 0; y < bufferrows; y++)//number of rows is 50% greater than the image height in pixels
		{
			pDest = &((*databuffer)[y*rowwidth]);
			pSource = rawbuffer + y*rbpitch;
			memcpy(pDest, pSource, rowwidth); //for rows, bytes to copy is equal to image width
		}
	}
	else if (sample_format == MFVideoFormat_RGB32 || sample_format == MFVideoFormat_ARGB32)
	{
		//TRM::Output::debug("Converting RGB32 to array - starting.");
		int bytes_per_pixel = 4;//32 bpp
		int rowwidth = width * bytes_per_pixel;
		int buffersize = width*height*bytes_per_pixel; 
		int bufferrows = height;

		if (databuffer->size() != buffersize)
		{
			databuffer->resize(buffersize);
		}

		for (int y = 0; y < bufferrows; y++)
		{
			pDest = &((*databuffer)[y*rowwidth]);
			pSource = rawbuffer + y*rbpitch;
			memcpy(pDest, pSource, rowwidth); //for rows, bytes to copy is equal to image width
		}
		//TRM::Output::debug("Converting RGB32 to array - finished.");
	}
	else
	{
		TRM::Output::console("No decoding function defined for this data subtype.");
		retval = false;
	}

	if (pBuffer)
	{
		pBuffer->Release();
	}
	if (p2DBuffer)
	{
		p2DBuffer->Release();
	}

	return retval;
}