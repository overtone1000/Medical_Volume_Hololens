#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "ViewProjection.h"
#include "Button.h"

class MenuNode
{
public:
	MenuNode();
	~MenuNode();

	void ReleaseResources();
	void SetParent(SpatialObject* parent);
	void InitializeButton(ID3D11Device * device, Button::ButtonParameters params, bool devicesupportsVPRT, ViewProjection * view_projection, std::wstring file);
	void AddNode(MenuNode* newnode);
	void Update(long long currenttime, PerspectiveTransform *pt);
	void Render(ID3D11DeviceContext * deviceContext);

private:
	SpatialObject* parent;
	Button this_node_button;
	std::vector<MenuNode*> children;
};

class TreeMenu : public MenuNode
{	
public:
	TreeMenu();
	~TreeMenu();
	void InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor);
};