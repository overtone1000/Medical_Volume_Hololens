#pragma once
#include <thread>
class Renderable
{
protected:
	std::thread initialization_thread;
	bool resources_initialized = false;
	bool context_initialized = false;
	bool rendering_enabled = true;
public:
	bool ResourcesInitialized();
	void EnableRendering();
	void DisableRendering();
	bool RenderingEnabled();
};