#include "pch.h"
#include "TreeMenu.h"

const XMVECTORF32 MenuNode::model_up = { 0,-1,0,1 };
const XMFLOAT3 MenuNode::model_up_f3(0, -1, 0);

MenuNode::MenuNode()
{
	SetModelRotationAxis(rotation_clockface_angle);
}

void MenuNode::InitializeAsButton(NodeButtonInitialization init, ButtonHandler* handler)
{
	MenuNode::MenuNode();
	this->anchor = init.anchor;
	this_node_button = new Button(init.device, handler, init.params, init.type, init.devicesupportsVPRT, init.view_projection);
	this_node_button->SetAnchor(init.anchor);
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

void MenuNode::SetAnchor(SpatialObject * parent)
{
	this->anchor = parent;
}

void MenuNode::SetModelRotationAxis(float clockface_angle)
{
	rotation_clockface_angle = clockface_angle;
	rotation_axis = XMVectorSet(sin(clockface_angle), -cos(clockface_angle), 0.0f, 0.0f);
}

void ParentNode::AddChildNode(MenuNode* newnode)
{
	children.push_back(newnode);
}

void ParentNode::Format(float angle_between)
{
	float span_angle = angle_between*(children.size()-1);
	/*
	if (children.size() == 1)
	{
		(*(children.begin()))->SetModelRotationAxis(rotation_clockface_angle);
	}
	else
	*/
	{
		float current_angle = rotation_clockface_angle - span_angle / 2.0f;
		float angle_step = span_angle / ((float)(children.size() - 1));
		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->SetModelRotationAxis(current_angle);
			current_angle += angle_step;
		}
	}
}

void ParentNode::Update(long long currenttime, PerspectiveTransform * headview)
{
	if (enabled)
	{
		XMVECTOR anchor_position = XMLoadFloat3(&XMFLOAT3(anchor->GetCurrentTransform().transform.position));
		XMVECTOR head_position = XMLoadFloat3(&(headview->GetOrigin()));
		XMVECTOR difference = XMVectorSubtract(anchor_position, head_position);
		XMVECTOR length = XMVector3Length(difference);
		float distance_to_anchor;
		XMStoreFloat(&distance_to_anchor, length);

		for (auto it = children.begin(); it != children.end(); it++)
		{
			(*it)->Update(currenttime, headview, anchor->GetObjectScaledRadius(), distance_to_anchor);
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
		float displacement_distance = (this_node_button->GetObjectScaledRadius()*3.0f + total_displacement_from_anchor);
		float angle = displacement_distance / head_to_anchor_distance;

		XMMATRIX rotation_matrix = DirectX::XMMatrixRotationAxis(rotation_axis, angle);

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
			(*it)->Update(currenttime, headview, displacement_distance, head_to_anchor_distance);
		}
	}
}

Button * MenuNode::GetButton()
{
	return this_node_button;
}


ParentNode::ParentNode()
{
	MenuNode::MenuNode();
}

void ParentNode::InitializeAsButton(NodeButtonInitialization init, ParentNode* parent)
{
	this->MenuNode::InitializeAsButton(init, this);
	this->parent = parent;
}

ParentNode::~ParentNode()
{
	MenuNode::~MenuNode();
}

void ParentNode::ButtonAction(long long currenttime, ButtonType type)
{
	children_displayed = !children_displayed;
	if (children_displayed)
	{
		ShowChildren();
		parent->HideOtherChildren(this);
	}
	else
	{
		HideChildren();
	}
}

void ParentNode::ShowChildren()
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Show();
	}
}

void ParentNode::HideChildren()
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->Hide();
	}
}

void ParentNode::HideOtherChildren(MenuNode * calling_child)
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		if((*it)!= calling_child)
		{
			(*it)->Hide();
		}
	}
}


void MedicalVolumeMenu::InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui)
{
	//this->Show();
	this->SetAnchor(anchor);
	this->SetModelRotationAxis(0.0f);

	//float radians_between = XM_PI / 4.0f;

	NodeButtonInitialization init;
	init.device = device;
	init.anchor = anchor;
	init.params.width = 0.05;
	init.params.height = 0.05;
	init.devicesupportsVPRT = devicesupportsVPRT;
	init.view_projection = view_projection;
	
	MenuNode* testnode = new MenuNode();
	init.type = ButtonType::Move;
	testnode->InitializeAsButton(init, ui);
	testnode->Show();
	this->AddChildNode(testnode);

	testnode = new MenuNode();
	init.type = ButtonType::Scale;
	testnode->InitializeAsButton(init, ui);
	testnode->Show();
	this->AddChildNode(testnode);

	testnode = new MenuNode();
	init.type = ButtonType::Window;
	testnode->InitializeAsButton(init, ui);
	testnode->Show();
	this->AddChildNode(testnode);

	testnode = new MenuNode();
	init.type = ButtonType::Rotate;
	testnode->InitializeAsButton(init, ui);
	testnode->Show();
	this->AddChildNode(testnode);

	this->Format(XM_PI / 4.0f);
}

void MedicalVolumeMenu::Test(long long currenttime)
{
	TRM_utils::debug("Intersection test working as of " + TRM_utils::tostring(currenttime));
}

void ImageStreamMenu::InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject * anchor, ButtonHandler * ui)
{
	//this->Show();
	this->SetAnchor(anchor);
	this->SetModelRotationAxis(0.0f);

	NodeButtonInitialization init;
	init.device = device;
	init.anchor = anchor;
	init.params.width = 0.05;
	init.params.height = 0.05;
	init.devicesupportsVPRT = devicesupportsVPRT;
	init.view_projection = view_projection;

	float angle_between = XM_PI / 16.0f;

	//float radians_between = XM_PI / 4.0f;

	ParentNode* spatial_parent_node = new ParentNode();
	init.type = ButtonType::Move;
	spatial_parent_node->InitializeAsButton(init, this);
	spatial_parent_node->Show();

	this->AddChildNode(spatial_parent_node);
	this->Format(angle_between);

	init.anchor = spatial_parent_node->GetButton();

	MenuNode* testnode = new MenuNode();
	init.type = ButtonType::Move;
	testnode->InitializeAsButton(init, ui);
	spatial_parent_node->AddChildNode(testnode);

	testnode = new MenuNode();
	init.type = ButtonType::Scale;
	testnode->InitializeAsButton(init, ui);
	spatial_parent_node->AddChildNode(testnode);

	testnode = new MenuNode();
	init.type = ButtonType::Rotate;
	testnode->InitializeAsButton(init, ui);
	spatial_parent_node->AddChildNode(testnode);

	spatial_parent_node->Format(angle_between);
}
