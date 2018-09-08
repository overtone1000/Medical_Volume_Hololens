#pragma once

#include <d3d11_1.h>
#include <vector>
#include "D3D_Renderable.h"

class D3D_RenderableCollection : public D3D_Renderable
{
private:
	std::vector<D3D_Renderable*> children;

public:
	void Add(D3D_Renderable* new_child);
	void Remove(D3D_Renderable* child_to_remove);

	void Update(ID3D11Device* device);
	void Render(ID3D11DeviceContext* context);
};