#include "pch.h"
#include "WiFiDirectManager.h"

void WiFiDirectManager::Initialize()
{
	String^ deviceSelector = WiFiDirectDevice::GetDeviceSelector(WiFiDirectDeviceSelectorType::AssociationEndpoint);
	Vector<String^>^ requestedProperties = ref new Vector<String^>();
	requestedProperties->Append("System.Devices.WiFiDirect.InformationElements");
	deviceWatcher = Windows::Devices::Enumeration::DeviceInformation::CreateWatcher(deviceSelector, requestedProperties);
}
