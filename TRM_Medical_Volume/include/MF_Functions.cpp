#include "pch.h"
#include "MF_Functions.h"
#include "MF_Functions.h"

bool MF_Functions::sample_to_array_compressedgeneric(std::vector<unsigned char>* databuffer, IMFSample * pSample, int* size)
{
	HRESULT hr;
	bool retval = true;

	IMFMediaBuffer* pBuffer = nullptr;

	hr = pSample->ConvertToContiguousBuffer(&pBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Contiguous buffer conversion failed.");
		retval = false;
	}

	BYTE* rawbuffer;
	DWORD length;
	DWORD maxsize = *size;
	hr = pBuffer->Lock(&rawbuffer, &maxsize, &length);
	if (hr != S_OK)
	{
		TRM_utils::console("Couldn't lock p2DBuffer");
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
		TRM_utils::console("Size discrepancy");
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
		TRM_utils::console("Contiguous buffer conversion failed.");
		return false;
	}

	IMF2DBuffer2 * p2DBuffer;
	hr = pBuffer->QueryInterface<IMF2DBuffer2>(&p2DBuffer);
	if (hr != S_OK)
	{
		TRM_utils::console("Interface query failed.");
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
		TRM_utils::console("Couldn't lock p2DBuffer");
		retval = false;
	}

	if (sample_format == MFVideoFormat_NV12)
	{
		void* pDest;
		void* pSource;

		int buffersize = width*height*1.5;
		int bufferrows = height*1.5;
		
		if (databuffer->size() != buffersize)
		{
			databuffer->resize(buffersize);
		}

		for (int y = 0; y < bufferrows; y++)//number of rows is 50% greater than the image height in pixels
		{
			pDest = &((*databuffer)[y*width]);
			pSource = rawbuffer + y*rbpitch;
			memcpy(pDest, pSource, width); //for rows, bytes to copy is equal to image width
		}
	}
	else
	{
		TRM_utils::console("No decoding function defined for this data subtype.");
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