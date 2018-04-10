#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "ViewProjection.h"
#include "Button.h"
#include "SpatialObject.h"

class MenuNode
{
public:
	//Create a basic menu node
	MenuNode();
	
	//Create the menu node as a button
	MenuNode(ID3D11Device * device, SpatialObject* anchor, ButtonHandler* handler, Button::ButtonParameters params, ButtonType type, bool devicesupportsVPRT, ViewProjection * view_projection);

	~MenuNode();

	void ReleaseResources();
	void SetParent(SpatialObject* parent);
	void SetModelRotationAxis(float clockface_angle);

	void QueueNode(MenuNode* newnode);
	void Format(float span_angle);

	void Update(long long currenttime, PerspectiveTransform *pt);
	void Render(ID3D11DeviceContext * deviceContext);

	void Show();
	void Hide();

protected:
	Button* this_node_button=nullptr;
	SpatialObject* anchor = nullptr;

	void Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance);
	
	//bool button_initialized = false;
	bool enabled = false;
	
	float rotation_clockface_angle = 0;
	XMVECTOR rotation_axis;
	std::vector<MenuNode*> children;

	static const XMVECTORF32 model_up;
	static const XMFLOAT3 model_up_f3;
};

class ParentNode :
	public MenuNode,
	public ButtonHandler
{
public:
	//A parent node handles the button action of its own button to display its children
	void ButtonAction(long long currenttime, ButtonType type);
private:
	bool children_displayed = false;
};

class MedicalVolumeMenu : public MenuNode
{	
public:
	void InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
	void Test(long long currenttime);
};

class ImageStreamMenu : public MenuNode
{
public:
	void InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
};