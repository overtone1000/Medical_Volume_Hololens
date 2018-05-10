#include "pch.h"
#include "TreeMenu.h"

const XMVECTORF32 MenuNode::model_up = { 0,-1,0,1 };
const XMFLOAT3 MenuNode::model_up_f3(0, -1, 0);

MenuNode::MenuNode()
{
	SetModelRotationAxis(rotation_clockface_angle);
}

Button*  MenuNode::InitializeAsButton(NodeButtonInitialization init, ButtonType type, ButtonHandler* handler)
{
	MenuNode::MenuNode();
	this->anchor = init.anchor;
	this_node_button = new Button(init.device, handler, init.params, type, init.devicesupportsVPRT, init.view_projection);
	this_node_button->SetAnchor(init.anchor);
	return this_node_button;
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

Button* ParentNode::CreateChildNode(NodeButtonInitialization init, ButtonType type, ButtonHandler* handler)
{
	MenuNode* newnode = new MenuNode();
	Button* retval = newnode->InitializeAsButton(init, type, handler);
	this->AddChildNode(newnode);
	return retval;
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
			(*it)->Format(angle_between); //cascade formatting down to children nodes
		}
	}
}

long long ParentNode::Show(long long currenttime)
{
	long long retval = MenuNode::Show(currenttime); //The parent node should enable itself when shown
	if (children_displayed)
	{
		//The parent node has to show all its children when it is shown.
		retval = ShowChildren(currenttime);
	}
	return retval; //return the time the transition is finished
}

long long ParentNode::Hide(long long currenttime)
{
	long long retval = MenuNode::Hide(currenttime);
	if (children_displayed)
	{
		//The parent node has to hide all its children when it is hidden.
		retval = HideChildren(currenttime);
	}
	return retval; //return the time the transition is finished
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

//void MenuNode::Enable(long long currenttime)
//{
//	enabled = true;
//	MenuNode::Show(currenttime); //Don't call overloaded version of show here or it will loop infintely.
//}

bool MenuNode::Enabled()
{
	return enabled;
}

long long MenuNode::Show(long long currenttime)
{
	enabled = true;
	render_transitioning = true;
	fading_out = false;
	transition_start_time = currenttime;
	transition_stop_time = transition_start_time + transition_length;
	start_alpha = last_alpha;

	return transition_stop_time; //return the time the transition is finished
}

long long MenuNode::Hide(long long currenttime)
{
	transition_start_time = currenttime;
	render_transitioning = true;
	fading_out = true;
	transition_stop_time = transition_start_time + transition_length;
	start_alpha = last_alpha;

	return transition_stop_time; //return the time the transition is finished
}

void MenuNode::Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance)
{
	if (enabled)
	{
		(UpdateAlpha(currenttime));

		float displacement_distance = (this_node_button->GetObjectScaledRadius()*4.0f + total_displacement_from_anchor);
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

void MenuNode::UpdateAlpha(long long currenttime)
{
	if (!render_transitioning)
	{
		return;
	}

	if (currenttime >= transition_stop_time)
	{
		if (fading_out) 
		{ 
			last_alpha = 0.0f;
			if (AllChildrenDisabled())
			{
				enabled = false;
			}
		}
		else 
		{ 
			last_alpha = 1.0f; 
		}
		render_transitioning = false;
	}
	else
	{
		double progress = (double)(currenttime - transition_start_time) / (double)(transition_stop_time - transition_start_time);
		if (fading_out)
		{
			last_alpha = start_alpha*(1.0f - progress);
		}
		else
		{
			last_alpha = start_alpha*(1.0f - progress) + progress;
		}
	}

	if (last_alpha > 1.0)
	{
		last_alpha = 1.0f;
	}
	else if (last_alpha < 0.0f)
	{
		last_alpha = 0.0f;
	}

	if (this_node_button)
	{
		this_node_button->SetAlpha(last_alpha);
	}
}

ParentNode::ParentNode()
{
	MenuNode::MenuNode();
	enabled = true; //Parent nodes should always be enabled.
}

Button* ParentNode::InitializeAsButton(NodeButtonInitialization init, ButtonType type, ParentNode* parent)
{
	this->parent = parent;
	return this->MenuNode::InitializeAsButton(init, type, this);
}

ParentNode::~ParentNode()
{
	MenuNode::~MenuNode();
}

void ParentNode::ButtonAction(long long currenttime, Button* button)
{
	children_displayed = !children_displayed;
	if (children_displayed)
	{
		long long sibling_hiding_time = parent->HideNeices(currenttime, this);
		ShowChildren(sibling_hiding_time); //If no hiding needed, show this node's children right away
	}
	else
	{
		HideChildren(currenttime);
	}
}

bool ParentNode::AllChildrenDisabled()
{
	for (auto it = children.begin(); it != children.end(); it++)
	{
		if ((*it)->Enabled())
		{
			return false;
		}
	}
	return true;
}

bool ParentNode::ChildrenDisplayed()
{
	return children_displayed;
}

//void ParentNode::EnableChildren(long long currenttime)
//{
//	//if (this_node_button)
//	//{
//	//	this_node_button->SetToggle(true);
//	//}
//	for (auto it = children.begin(); it != children.end(); it++)
//	{
//		(*it)->Show(currenttime);
//	}
//}

void ParentNode::SetChildrenDisplayed(bool display_children)
{
	children_displayed = display_children;
}

long long  ParentNode::ShowChildren(long long currenttime)
{
	long long retval = currenttime;
	long long next_time = currenttime;
	long long split = transition_length / children.size();
	for (auto it = children.begin(); it != children.end(); it++)
	{
		long long child_result = (*it)->Show(next_time);
		next_time += split;
		if (child_result > retval)
		{
			retval = child_result;
		}
	}
	return retval; //Return the time the transition is finished
}

long long  ParentNode::HideChildren(long long currenttime)
{
	long long retval = currenttime;
	long long next_time = currenttime;
	long long split = transition_length / (children.size() - 1);
	for (auto it = children.begin(); it != children.end(); it++)
	{
		long long child_result = (*it)->Hide(next_time);
		next_time += split;
		if (child_result > retval)
		{
			retval = child_result;
		}
	}
	return retval; //Return the time the transition is finished
}

long long ParentNode::HideNeices(long long currenttime, ParentNode * calling_child)
{
	long long retval = currenttime;
	for (auto it = children.begin(); it != children.end(); it++)
	{
		if((*it)!= calling_child)
		{
			if ((*it)->ChildrenDisplayed())
			{
				(*it)->SetChildrenDisplayed(false);

				retval = (*it)->HideChildren(retval);

				//Change the button appearance
				if ((*it)->GetButton())
				{
					(*it)->GetButton()->SetToggle(false);
				}
			}
		}
	}
	return retval;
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

	float angle_between = XM_PI / 16.0f;
	
	this->CreateChildNode(init, ButtonType::Move, ui);
	this->CreateChildNode(init, ButtonType::Scale, ui);
	this->CreateChildNode(init, ButtonType::Window, ui);
	this->CreateChildNode(init, ButtonType::Rotate, ui);

	this->Format(angle_between);
}

void MedicalVolumeMenu::Test(long long currenttime)
{
	TRM_utils::debug("Intersection test working as of " + TRM_utils::tostring(currenttime));
}

void ImageStreamMenu::InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject * anchor, ButtonHandler * ui)
{
	this->Hide(0); //Start off invisible.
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

	//Interaction Mode Tree
	ParentNode* interaction_mode_node = new ParentNode();
	init.params.toggleable = true;
	interaction_mode_node->InitializeAsButton(init, ButtonType::Interaction_Mode, this);
	this->AddChildNode(interaction_mode_node);

	init.anchor = interaction_mode_node->GetButton();
	init.params.toggleable = true;
	mode_group[ButtonType::Move]=interaction_mode_node->CreateChildNode(init, ButtonType::Move,ui);
	mode_group[ButtonType::Scale] =interaction_mode_node->CreateChildNode(init, ButtonType::Scale, ui); //This scale sends its actions to the underlying handler ("ui")
	mode_group[ButtonType::Rotate] =interaction_mode_node->CreateChildNode(init, ButtonType::Rotate, ui);
	mode_group[ButtonType::None] =interaction_mode_node->CreateChildNode(init, ButtonType::None, ui);
	//interaction_mode_node->Format(angle_between);

	//Perspective Tree
	ParentNode* perspective_node = new ParentNode();
	init.params.toggleable = true;
	perspective_node->InitializeAsButton(init, ButtonType::Perspective, this);
	this->AddChildNode(perspective_node);

	init.anchor = perspective_node->GetButton();
	init.params.toggleable = false;
	perspective_node->CreateChildNode(init, ButtonType::Face_Me, ui);
	init.params.toggleable = true;
	perspective_node->CreateChildNode(init, ButtonType::Lock, ui);
	//perspective_node->Format(angle_between);

	//Scale Tree
	ParentNode* scale_node = new ParentNode();
	init.params.toggleable = true;
	scale_node->InitializeAsButton(init, ButtonType::Scale, this); //This scale sends its actions to the TreeMenu
	this->AddChildNode(scale_node);

	init.anchor = scale_node->GetButton();
	init.params.toggleable = false;
	scale_node->CreateChildNode(init, ButtonType::Load, ui);
	scale_node->CreateChildNode(init, ButtonType::Save, ui);

	//Finally, format the parent TreeMenu
	this->Format(angle_between);
}

void ImageStreamMenu::ModeChange(ButtonType type)
{
	bool toggle;
	for (auto it = mode_group.begin(); it != mode_group.end(); it++)
	{
		toggle = it->second->GetButtonType() == type;
		if(it->second->GetButtonType()!= type)
		{ it->second->SetToggle(false); } 
		//Don't need to toggle the selected button to true; it does that itself
	}
}

long long OriginNode::Show(long long currenttime)
{
	//The OriginNode always has to enable its children when it is shown.
	MenuNode::Show(currenttime);
	SetChildrenDisplayed(true);
	return ShowChildren(currenttime);
}

void OriginNode::Update(long long currenttime, PerspectiveTransform * headview)
{
	if (enabled)
	{
		XMVECTOR anchor_position = XMLoadFloat3(&XMFLOAT3(anchor->GetCurrentTransform().transform.position));
		XMVECTOR head_position = XMLoadFloat3(&(headview->GetOrigin()));

		XMVECTOR difference = XMVectorSubtract(anchor_position, head_position);
		XMVECTOR length = XMVector3Length(difference);

		float distance_to_anchor;
		XMStoreFloat(&distance_to_anchor, length);

		//OriginNode needs to fix headview so that the menu doesn't rotate with head rotation.
		//This isn't working.
		//PerspectiveTransform modified_head_view(headview->GetOrigin(), anchor->HeadToObject(), DXMathHelper::Constants::RightHandedCoordinateSystem::up);

		for (auto it = children.begin(); it != children.end(); it++)
		{
			//(*it)->Update(currenttime, &modified_head_view, anchor->GetObjectScaledRadius(), distance_to_anchor);
			(*it)->Update(currenttime, headview, anchor->GetObjectScaledRadius(), distance_to_anchor);
		}
	}
}
