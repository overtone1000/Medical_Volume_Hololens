#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "ViewProjection.h"
#include "Button.h"
#include "SpatialObject.h"

class MenuNode
{
public:
	MenuNode();
	~MenuNode();

	void ReleaseResources();
	void SetParent(SpatialObject* parent);
	void SetModelRotationAxis(float clockface_angle);
	void AddNode(MenuNode* newnode);
	void Update(long long currenttime, PerspectiveTransform *pt);
	void Render(ID3D11DeviceContext * deviceContext);

	void Show();
	void Hide();

	Button* this_node_button;

protected:
	
	SpatialObject* anchor;

	void Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance);
	
	//bool button_initialized = false;
	bool enabled = false;
	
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