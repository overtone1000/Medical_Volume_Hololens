#include "pch.h"
#include "Streamer.h"

Streamer::Streamer()
{
	//Doesn't look like DirectShow library is compatible with UWP? Hm.
	//http://longqian.me/2017/02/07/hololens-streaming/ may be an alternative.
	//https://github.com/toolboc/UWPStreamer another example, open source but in C#

	/*
	HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	
	if (FAILED(hr))
	{
		TRM_utils::debug("Could not execute CoInitializeEx.");
		return;
	}

	IGraphBuilder *pGraph;
	hr = CoCreateInstance(CLSID_FilterGraph, NULL,CLSCTX_INPROC_SERVER, IID_IGraphBuilder, (void **)&pGraph);
	if (FAILED(hr))
	{
		TRM_utils::debug("Could not execute CoCreateInstance");
		return;
	}
	*/
}
