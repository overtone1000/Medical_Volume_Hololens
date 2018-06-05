#include "D3D_ImageStream.h"

void D3D_ImageStream::Update()
{
	if (!Initialized())
	{
		return;
	}
}

void D3D_ImageStream::Render()
{
	if (!Initialized())
	{
		return;
	}

	D3D_Engine::BeginScene(XMFLOAT4(1,0,0,1));

	D3D_Engine::EndScene();
}
