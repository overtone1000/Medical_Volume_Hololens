#include "pch.h"
#include "DS_Grabber.h"

DS_Grabber::DS_Grabber()
{
	CoInitialize(NULL);
}

DS_Grabber::~DS_Grabber()
{
	CoUninitialize();
}

std::vector<int> DS_Grabber::EnumerateVideoDevicesToConsole()
{
	IEnumMoniker * pEnum = nullptr;
	HRESULT h = EnumerateDevices(CLSID_VideoInputDeviceCategory, &pEnum);
	//HRESULT h = EnumerateDevices(CLSID_AudioInputDeviceCategory, &pEnum);

	if (h == VFW_E_NOT_FOUND)
	{
		TRM_utils::console("No capture devices found.");
	}

	return DisplayDeviceInformation(pEnum);
}

IPin * DS_Grabber::GetPin(IBaseFilter * pFilter, PIN_DIRECTION PinDir)
{
	BOOL       bFound = FALSE;
	IEnumPins  *pEnum;
	IPin       *pPin;

	pFilter->EnumPins(&pEnum);
	while (pEnum->Next(1, &pPin, 0) == S_OK)
	{
		PIN_DIRECTION PinDirThis;
		pPin->QueryDirection(&PinDirThis);
		if (bFound = (PinDir == PinDirThis))
			break;
		pPin->Release();
	}
	pEnum->Release();
	return (bFound ? pPin : 0);
}

HRESULT DS_Grabber::InitCaptureGraphBuilder(IGraphBuilder ** ppGraph, ICaptureGraphBuilder2 ** ppBuild)
{
	if (!ppGraph || !ppBuild)
	{
		return E_POINTER;
	}
	IGraphBuilder *pGraph = NULL;
	ICaptureGraphBuilder2 *pBuild = NULL;

	// Create the Capture Graph Builder.
	HRESULT hr = CoCreateInstance(CLSID_CaptureGraphBuilder2, NULL,
		CLSCTX_INPROC_SERVER, IID_ICaptureGraphBuilder2, (void**)&pBuild);
	if (SUCCEEDED(hr))
	{
		// Create the Filter Graph Manager.
		hr = CoCreateInstance(CLSID_FilterGraph, 0, CLSCTX_INPROC_SERVER,
			IID_IGraphBuilder, (void**)&pGraph);
		if (SUCCEEDED(hr))
		{
			// Initialize the Capture Graph Builder.
			pBuild->SetFiltergraph(pGraph);

			// Return both interface pointers to the caller.
			*ppBuild = pBuild;
			*ppGraph = pGraph; // The caller must release both interfaces.
			return S_OK;
		}
		else
		{
			pBuild->Release();
		}
	}
	return hr; // Failed
}

bool DS_Grabber::CreateMediaSource(int device_index, ISampleGrabberCB* cb, int callback_index)
{
	HRESULT h;

	IGraphBuilder *pGraph;
	ICaptureGraphBuilder2 *pBuild;

	h=InitCaptureGraphBuilder(&pGraph, &pBuild);
	if (h != S_OK)
	{
		TRM_utils::console("Could not create GraphBuilder and CaptureGraphBuilder");
		return false;
	}

	IEnumMoniker * pEnum=nullptr;
	h = EnumerateDevices(CLSID_VideoInputDeviceCategory, &pEnum);
	//HRESULT h = EnumerateDevices(CLSID_AudioInputDeviceCategory, &pEnum);

	if (h == VFW_E_NOT_FOUND)
	{
		TRM_utils::console("No capture devices found.");
		return false;
	}

	int count = 0;
	IMoniker *pMoniker = NULL;
	while (pEnum->Next(1, &pMoniker, NULL) == S_OK)
	{
		count++;
		if (count == device_index)
		{
			break;
		}
	}

	// Create a source filter
	IBaseFilter* pSource = NULL;
	h = pMoniker->BindToObject(0, 0, IID_IBaseFilter, (void**)&pSource);
	if (SUCCEEDED(h))
	{
		h = pGraph->AddFilter(pSource, L"Source Filter");
	}
	else
	{
		TRM_utils::console("Unable to create source filter.");
		return false;
	}
		
	IPin* pSourceOut = GetPin(pSource, PINDIR_OUTPUT);
	if (!pSourceOut) {

		TRM_utils::console("Unable to obtain source pin");
		return false;
	}

	/*
	AM_MEDIA_TYPE pmt;
	ZeroMemory(&pmt, sizeof(AM_MEDIA_TYPE));
	pmt.majortype = MEDIATYPE_Video;
	pmt.subtype = MEDIASUBTYPE_YUY2;
	pmt.formattype = FORMAT_VideoInfo;
	pmt.bFixedSizeSamples = TRUE;
	pmt.cbFormat = 88;
	pmt.lSampleSize = 614400;
	pmt.bTemporalCompression = FALSE;
	VIDEOINFOHEADER format;
	ZeroMemory(&format, sizeof(VIDEOINFOHEADER));
	format.bmiHeader.biSize = 40;
	format.bmiHeader.biWidth = 640;
	format.bmiHeader.biHeight = 480;
	format.bmiHeader.biPlanes = 1;
	format.bmiHeader.biBitCount = 16;
	format.bmiHeader.biCompression = 844715353;
	format.bmiHeader.biSizeImage = 614400;
	pmt.pbFormat = (BYTE*)&format;
	
	IAMStreamConfig* pStrmConfig;
	h = pBuild->FindInterface(NULL,
		&CLSID_VideoInputDeviceCategory,
		pSource,
		IID_IAMStreamConfig,
		(void**)&pStrmConfig);
	if (h != S_OK)
	{
		TRM_utils::console("Couldn't create pointer to device configuration pin.");
		return false;
	}

	h = pStrmConfig->SetFormat(&pmt);
	if (h != S_OK)
	{
		TRM_utils::console("Couldn't set device format.");
		return false;
	}
	*/

	IBaseFilter* pSampleGrabber;
	h = CoCreateInstance(CLSID_SampleGrabber, NULL, CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(&pSampleGrabber));
	if (h != S_OK)
	{
		TRM_utils::console("Couldn't create sample grabber filter.");
		return false;
	}

	h = pGraph->AddFilter(pSampleGrabber, L"SampleGrabber");
	if (h != S_OK)
	{
		TRM_utils::console("Couldn't add sample grabber filter to graph.");
		return false;
	}

	ISampleGrabber* pSampleGrabber_isg;
	h = pSampleGrabber->QueryInterface(IID_PPV_ARGS(&pSampleGrabber_isg));
	if (h != S_OK)
	{
		TRM_utils::console("Couldn't create sample grabber interface.");
		return false;
	}

	AM_MEDIA_TYPE mt;
	ZeroMemory(&mt, sizeof(mt));
	mt.majortype = MEDIATYPE_Video;
	mt.subtype = MEDIASUBTYPE_RGB24;

	h = pSampleGrabber_isg->SetMediaType(&mt);
	if (h!=S_OK)
	{
		TRM_utils::console("Coun't change sample grabber media type.");
		return false;
	}

	//here we provide our callback:
	h = pSampleGrabber_isg->SetCallback(cb, callback_index);
	if (h != S_OK)
	{
		TRM_utils::console("Can't set callback");
		return false;
	}

	//connect USB2.0 Camera and SampleGrabber
	h = pBuild->RenderStream(NULL, NULL, pSource, NULL, pSampleGrabber);
	if (h != S_OK)
	{
		TRM_utils::console("Can't render stream to SampleGrabber");
		return false;
	}

	IBaseFilter *pNullF = NULL;
	h = CoCreateInstance(CLSID_NullRenderer, NULL, CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(&pNullF));
	if (FAILED(h))
	{
		return false;
	}

	h = pGraph->AddFilter(pNullF, L"Null Filter");
	if (FAILED(h))
	{
		return false;
	}

	//connect  SampleGrabber and null renderer
	h = pBuild->RenderStream(NULL, NULL, pSampleGrabber, NULL, pNullF);
	if (h != S_OK)
	{
		TRM_utils::console("Can't render stream to null renderer");
		return false;
	}

	SAFE_RELEASE(pBuild);
	SAFE_RELEASE(pGraph);
	SAFE_RELEASE(pMoniker);
	SAFE_RELEASE(pSourceOut);
	SAFE_RELEASE(pSource);

	TRM_utils::console("Graph filter created successfully.");
	return true;
}

HRESULT DS_Grabber::EnumerateDevices(REFGUID category, IEnumMoniker **ppEnum)
{
	// Create the System Device Enumerator.
	ICreateDevEnum *pDevEnum;
	HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, NULL,
		CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDevEnum));

	if (SUCCEEDED(hr))
	{
		// Create an enumerator for the category.
		hr = pDevEnum->CreateClassEnumerator(category, ppEnum, 0);
		if (hr == S_FALSE)
		{
			hr = VFW_E_NOT_FOUND;  // The category is empty. Treat as an error.
		}
		pDevEnum->Release();
	}
	return hr;
}

std::vector<int> DS_Grabber::DisplayDeviceInformation(IEnumMoniker * pEnum)
{
	IMoniker *pMoniker = NULL;

	std::vector<int> result;

	TRM_utils::console("");
	TRM_utils::console("");
	TRM_utils::console("Devices Found:");
	TRM_utils::console("");

	int count = 0;
	while (pEnum->Next(1, &pMoniker, NULL) == S_OK)
	{
		count++;
		result.push_back(count);

		IPropertyBag *pPropBag;
		HRESULT hr = pMoniker->BindToStorage(0, 0, IID_PPV_ARGS(&pPropBag));
		if (FAILED(hr))
		{
			pMoniker->Release();
			continue;
		}

		VARIANT var;
		VariantInit(&var);

		// Get description or friendly name.
		hr = pPropBag->Read(L"Description", &var, 0);
		if (FAILED(hr))
		{
			hr = pPropBag->Read(L"FriendlyName", &var, 0);
		}
		if (SUCCEEDED(hr))
		{
			std::wstring wname = var.bstrVal;
			std::string name = TRM_utils::utf8_encode(wname);
			TRM_utils::console(TRM_utils::tostring(count) + ". " + name);
			VariantClear(&var);
		}

		hr = pPropBag->Write(L"FriendlyName", &var);

		// WaveInID applies only to audio capture devices.
		hr = pPropBag->Read(L"WaveInID", &var, 0);
		if (SUCCEEDED(hr))
		{
			TRM_utils::console("WaveIn ID: " + TRM_utils::tostring(var.lVal));
			VariantClear(&var);
		}

		hr = pPropBag->Read(L"DevicePath", &var, 0);
		if (SUCCEEDED(hr))
		{
			// The device path is not intended for display.
			std::wstring wpath = var.bstrVal;
			std::string path = TRM_utils::utf8_encode(wpath);
			TRM_utils::console("Device path: "+ path);
			VariantClear(&var);
		}

		TRM_utils::console("");

		pPropBag->Release();
		pMoniker->Release();
	}

	return result;
}
