#pragma once

#include "Dshow.h"
#include "SampleGrabber.h"
#include "d3d11.h"
#include "TRM_utils.h"
#include "Stringapiset.h"

EXTERN_C const CLSID CLSID_NullRenderer;

#pragma comment(lib, "STRMBASE.LIB")
#pragma comment(lib, "strmiids")

#define SAFE_RELEASE(p) { if(p){(p)->Release();(p)=NULL;}}

class DS_Grabber
{
public:
	DS_Grabber();
	~DS_Grabber();

	std::vector<int> EnumerateVideoDevicesToConsole();
	bool CreateMediaSource(int device_index, ISampleGrabberCB* cb, int callback_index);

private:
	IPin *GetPin(IBaseFilter *pFilter, PIN_DIRECTION PinDir);
	HRESULT InitCaptureGraphBuilder(
		IGraphBuilder **ppGraph,  // Receives the pointer.
		ICaptureGraphBuilder2 **ppBuild  // Receives the pointer.
	);
	
	HRESULT EnumerateDevices(REFGUID category, IEnumMoniker **ppEnum);
	std::vector<int> DisplayDeviceInformation(IEnumMoniker *pEnum);

	
};