#include "pch.h"
#include "SampleGrabberCallback.h"

STDMETHODIMP SampleGrabberCallback::SampleCB(double SampleTime, IMediaSample *pSample)
{
	TRM_utils::console("Sample grabber callback called successfully.");
	if (!pSample)
		return E_POINTER;
	long sz = pSample->GetActualDataLength();
	BYTE *pBuf = NULL;
	pSample->GetPointer(&pBuf);
	if (sz <= 0 || pBuf == NULL) return E_UNEXPECTED;
	for (int i = 0; i<sz; i += 2)
		pBuf[i] = 255 - pBuf[i];
	pSample->Release();
	return S_OK;
}