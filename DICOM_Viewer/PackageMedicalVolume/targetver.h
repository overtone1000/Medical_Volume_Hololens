#pragma once

// Including SDKDDKVer.h defines the highest available Windows platform.

// If you wish to build your application for a previous Windows platform, include WinSDKVer.h and
// set the _WIN32_WINNT macro to the platform you wish to support before including SDKDDKVer.h.

#include <WinSock2.h>//avoid mucking up winsock2 stuff; if still getting errors, something else is including winsock2 first.
#include <SDKDDKVer.h>
