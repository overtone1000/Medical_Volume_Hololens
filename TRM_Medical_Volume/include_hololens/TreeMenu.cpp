#include "pch.h"
#include "TreeMenu.h"

MenuNode::MenuNode()
{

}

MenuNode::~MenuNode()
{
	ReleaseResources();
}

void MenuNode::ReleaseResources()
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->ReleaseResources();
		delete (*it);
		(*it) = nullptr;
	}
	children.clear();
}

void MenuNode::SetParent(SpatialObject * parent)
{
	this->parent = parent;
}

void MenuNode::InitializeButton(ID3D11Device * device, Button::ButtonParameters params, bool devicesupportsVPRT, ViewProjection * view_projection, std::wstring file)
{
	this_node_button.InitializeButton(device, params, devicesupportsVPRT, view_projection, file);
	this_node_button.SetAnchor(parent);
}

void MenuNode::AddNode(MenuNode* newnode)
{
	children.push_back(newnode);
}

void MenuNode::Update(long long currenttime, PerspectiveTransform * pt)
{
	this_node_button.Update(currenttime,pt);
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Update(currenttime, pt);
	}
}

void MenuNode::Render(ID3D11DeviceContext * deviceContext)
{
	this_node_button.Render(deviceContext);
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Render(deviceContext);
	}
}



TreeMenu::TreeMenu()
{
}

TreeMenu::~TreeMenu()
{
	MenuNode::ReleaseResources();
}

void TreeMenu::InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor)
{
	this->SetParent(anchor);

	MenuNode* testnode=new MenuNode();
	testnode->SetParent(anchor);
	
	Button::ButtonParameters params;
	params.width = 0.05;
	params.height = 0.05;
	std::wstring file(Windows::ApplicationModel::Package::Current->InstalledLocation->Path->Begin());
	file += L"\\Icons\\TestIcon.png";
	
	testnode->InitializeButton(device, params, devicesupportsVPRT, view_projection, file);

	this->AddNode(testnode);
}