#pragma once

#include "..\Common\TRM_utils.h"
#include <collection.h>

using namespace Windows::Devices::WiFiDirect;
using namespace Windows::Foundation::Collections;
using namespace Platform;
using namespace Platform::Collections;

class WiFiDirectManager {
	void Initialize();
	WiFiDirectDevice^ wfdDevice;
	Windows::Devices::Enumeration::DeviceWatcher^ deviceWatcher;
};