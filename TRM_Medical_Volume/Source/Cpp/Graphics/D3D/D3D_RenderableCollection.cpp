#include "D3D_RenderableCollection.h"

void D3D_RenderableCollection::AddChild(D3D_Renderable * new_child)
{
	children.insert(new_child);
}

void D3D_RenderableCollection::Remove(D3D_Renderable * child_to_remove)
{
	children.erase(child_to_remove);
}

void D3D_RenderableCollection::Update(ID3D11Device * device)
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Update(device);
	}
}

void D3D_RenderableCollection::Render(ID3D11DeviceContext * context)
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Render(context);
	}
}