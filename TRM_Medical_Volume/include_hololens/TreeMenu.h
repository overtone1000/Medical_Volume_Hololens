#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "ViewProjection.h"
#include "Button.h"
#include "SpatialObject.h"
#include "map"

class MenuNode
{
public:
	//Create a basic menu node
	MenuNode();
	
	struct NodeButtonInitialization
	{
		ID3D11Device* device;
		SpatialObject* anchor;
		Button::ButtonParameters params;
		bool devicesupportsVPRT;
		ViewProjection* view_projection;

	};

	//Create the menu node as a button
	Button* InitializeAsButton(NodeButtonInitialization init, ButtonType type, ButtonHandler* handler);

	~MenuNode();

	void ReleaseResources();
	void SetAnchor(SpatialObject* parent);
	void SetModelRotationAxis(float clockface_angle);

	void Render(ID3D11DeviceContext * deviceContext);

	probably need to separate showing children and enabling children

	void Show(long long currenttime);
	void Hide(long long currenttime);

	virtual void ShowChildren(long long currenttime) {}; //Empty function filled by derived "ParentNode" class
	virtual void HideChildren(long long currenttime) {}; //Empty function filled by derived "ParentNode" class
	virtual void Format(float angle_between) {};  //Empty function filled by derived "ParentNode" class

	void Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance);
	Button* GetButton();

protected:
	Button* this_node_button=nullptr;
	SpatialObject* anchor = nullptr;

	//bool button_initialized = false;
	bool enabled = false;
	
	float rotation_clockface_angle = 0;
	XMVECTOR rotation_axis;
	std::vector<MenuNode*> children;

	static const XMVECTORF32 model_up;
	static const XMFLOAT3 model_up_f3;

	bool render_transitioning = false;
	bool fading_out = true;
	float last_alpha = 0.0f;
	float start_alpha = 0.0f;
	long long transition_start_time = 0;
	long long transition_stop_time = 0;
	const long long transition_length = 10000000;
	void UpdateAlpha(long long currenttime);
};

//This is the origin node for an entire menu.
class ParentNode :
	public MenuNode,
	public ButtonHandler
{
public:
	ParentNode();
	Button* InitializeAsButton ( NodeButtonInitialization init, ButtonType type, ParentNode* parent);
	~ParentNode();

	Button* CreateChildNode(NodeButtonInitialization init, ButtonType type, ButtonHandler* handler);
	void AddChildNode(MenuNode* newnode);
	void Format(float angle_between);

	void Show(long long currenttime);
	void Hide(long long currenttime);

	void Update(long long currenttime, PerspectiveTransform* headview);

	//A parent node handles the button action of its own button to display its children
	void ButtonAction(long long currenttime, Button* button);

	void ShowChildren(long long currenttime);
	void HideChildren(long long currenttime);
	void HideNeices(long long currenttime, ParentNode* calling_child);

private:
	bool children_displayed = false;
	ParentNode* parent;
};

class MedicalVolumeMenu : public ParentNode
{	
public:
	void InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
	void Test(long long currenttime);
};

class ImageStreamMenu : public ParentNode
{
public:
	void InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
	void ModeChange(ButtonType type);
private:
	std::map<ButtonType, Button*> mode_group;
};