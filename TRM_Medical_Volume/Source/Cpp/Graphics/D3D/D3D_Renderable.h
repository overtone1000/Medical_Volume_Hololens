#pragma once

#include <d3d11_1.h>

class D3D_Renderable
{
public:
	void Enable();
	void Disable();
	virtual void Update(ID3D11Device* device) = 0;
	virtual void Render(ID3D11DeviceContext* context) = 0;
protected:
	bool enabled = true;
};