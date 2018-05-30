#include "Renderable.h"

bool Renderable::ResourcesInitialized()
{
	return resources_initialized;
}

void Renderable::EnableRendering()
{
	rendering_enabled = true;
}

void Renderable::DisableRendering()
{
	rendering_enabled = false;
}

bool Renderable::RenderingEnabled()
{
	return rendering_enabled;
}
