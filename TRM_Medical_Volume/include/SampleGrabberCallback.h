#pragma once

#include "SampleGrabber.h"
#include "Dshow.h"
#include "TRM_utils.h"
//#include "Stringapiset.h"

//#pragma comment(lib, "STRMBASE.LIB")
//#pragma comment(lib, "strmiids")

class SampleGrabberCallback : public ISampleGrabberCB
{
public:
	STDMETHODIMP QueryInterface(REFIID riid, void **ppv)
	{
		if (NULL == ppv) return E_POINTER;
		if (riid == __uuidof(IUnknown)) {
			*ppv = static_cast<IUnknown*>(this);
			return S_OK;
		}
		if (riid == __uuidof(ISampleGrabberCB)) {
			*ppv = static_cast<ISampleGrabberCB*>(this);
			return S_OK;
		}
		return E_NOINTERFACE;
	}
	STDMETHODIMP_(ULONG) AddRef() { TRM_utils::console("SampleGrabber AddRef called."); return S_OK; }
	STDMETHODIMP_(ULONG) Release() { TRM_utils::console("SampleGrabber Release called.");  return S_OK; }

	//ISampleGrabberCB
	STDMETHODIMP SampleCB(double SampleTime, IMediaSample *pSample);
	STDMETHODIMP BufferCB(double SampleTime, BYTE *pBuffer, long BufferLen) { TRM_utils::console("SampleGrabber BufferCB called.");  return S_OK; }
};