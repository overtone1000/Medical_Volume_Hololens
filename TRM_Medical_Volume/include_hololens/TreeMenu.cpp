#include "pch.h"
#include "TreeMenu.h"

const XMVECTORF32 MenuNode::model_up = { 0,-1,0,1 };
const XMFLOAT3 MenuNode::model_up_f3(0,-1,0);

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
		if (*it)
		{
			(*it)->ReleaseResources();
			delete (*it);
			(*it) = nullptr;
		}
	}
	children.clear();

	if (this_node_button)
	{
		delete this_node_button;
		this_node_button = nullptr;
	}
}

void MenuNode::SetParent(SpatialObject * parent)
{
	this->anchor = parent;
}

void MenuNode::SetModelRotationAxis(float clockface_angle)
{
	rotation_axis = XMVectorSet(sin(clockface_angle), -cos(clockface_angle), 0.0f, 0.0f);
}

void MenuNode::AddNode(MenuNode* newnode)
{
	children.push_back(newnode);
}

void MenuNode::Update(long long currenttime, PerspectiveTransform * headview)
{
	//Only called by the parent node. Maybe take it out and put it in inherited classes...
	if (enabled)
	{
		XMVECTOR anchor_position = XMLoadFloat3(&XMFLOAT3(anchor->GetCurrentTransform().transform.position));
		XMVECTOR head_position = XMLoadFloat3(&(headview->GetOrigin()));
		XMVECTOR difference = XMVectorSubtract(anchor_position, head_position);
		XMVECTOR length = XMVector3Length(difference);
		float radius;
		XMStoreFloat(&radius, length);

		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Update(currenttime, headview, anchor->GetObjectScaledRadius(), radius);
		}
	}
}

void MenuNode::Render(ID3D11DeviceContext * deviceContext)
{
	if (enabled)
	{
		if (this_node_button)
		{
			this_node_button->Render(deviceContext);
		}
		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Render(deviceContext);
		}
	}
}

void MenuNode::Show()
{
	enabled = true;
}

void MenuNode::Hide()
{
	enabled = false;
}

void MenuNode::Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance)
{
	if (enabled)
	{
		float displacement_distance = (this_node_button->GetObjectScaledRadius()*1.1f + total_displacement_from_anchor);
		float angle = displacement_distance / head_to_anchor_distance;

		XMMATRIX rotation_matrix = XMMatrixRotationAxis(rotation_axis, angle);

		XMVECTOR head_to_anchor = XMVectorSet(0, 0, head_to_anchor_distance, 1);
		//XMVECTOR up = XMVector3Transform(model_up, rotation_matrix);
		XMVECTOR rotated_head_to_anchor = XMVector3Transform(head_to_anchor, rotation_matrix);

		//subtract displacement from head_to_anchor to get the pseudo-position of the head for the look-at matrix
		XMVECTOR pseudo_head_position= XMVectorSubtract(rotated_head_to_anchor, head_to_anchor);
		
		XMFLOAT3 new_forward_f3;
		XMStoreFloat3(&new_forward_f3, rotated_head_to_anchor);

		XMFLOAT3 head_position_f3;
		XMStoreFloat3(&head_position_f3, pseudo_head_position);

		//XMFLOAT3 up_f3;
		//XMStoreFloat3(&up_f3, up);

		PerspectiveTransform new_model_pt;

		//up_f3 = XMFLOAT3(0, 1, 0);
		//new_forward_f3 = XMFLOAT3(0, 0, 1);
		//head_position_f3 = XMFLOAT3(0, 0, 0);
		new_model_pt.Set(head_position_f3, new_forward_f3, model_up_f3);
		this_node_button->Update(currenttime, anchor->GetCurrentTransform().transform.position, &new_model_pt, headview);

		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Update(currenttime, headview, anchor->GetObjectScaledRadius(), displacement_distance);
		}
	}
}


void ParentNode::ButtonAction(long long currenttime, ButtonType type)
{
	children_displayed = !children_displayed;
	if (children_displayed)
	{
		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Show();
		}
	}
	else
	{
		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Hide();
		}
	}
}


void MedicalVolumeMenu::InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui)
{
	//this->Show();
	this->SetParent(anchor);
	
	Button::ButtonParameters params;
	params.width = 0.05;
	params.height = 0.05;
	std::wstring file_base;
	std::wstring file_focused;
	std::wstring file_pressed;

	float radians_between = XM_PI / 4.0f;
	
	MenuNode* testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Move, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(radians_between*0.5f);
	testnode->Show();
	this->AddNode(testnode);

	testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Scale, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(-radians_between*0.5f);
	testnode->Show();
	this->AddNode(testnode);

	testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Window, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(radians_between*1.5f);
	testnode->Show();
	this->AddNode(testnode);

	testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Rotate, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(-radians_between*1.5f);
	testnode->Show();
	this->AddNode(testnode);
}

void MedicalVolumeMenu::Test(long long currenttime)
{
	TRM_utils::debug("Intersection test working as of " + TRM_utils::tostring(currenttime));
}

void ImageStreamMenu::InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject * anchor, ButtonHandler * ui)
{
	//this->Show();
	this->SetParent(anchor);

	Button::ButtonParameters params;
	params.width = 0.05;
	params.height = 0.05;
	std::wstring file_base;
	std::wstring file_focused;
	std::wstring file_pressed;

	float radians_between = XM_PI / 4.0f;

	MenuNode* testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Move, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(0);
	testnode->Show();
	this->AddNode(testnode);

	testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Scale, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(-radians_between);
	testnode->Show();
	this->AddNode(testnode);

	testnode = new MenuNode();
	testnode->SetParent(anchor);
	testnode->this_node_button = new Button(device, ui, params, ButtonType::Rotate, devicesupportsVPRT, view_projection);
	testnode->this_node_button->SetAnchor(anchor);
	testnode->SetModelRotationAxis(radians_between);
	testnode->Show();
	this->AddNode(testnode);
}
