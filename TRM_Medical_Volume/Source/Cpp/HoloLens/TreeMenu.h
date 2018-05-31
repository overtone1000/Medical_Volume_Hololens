#pragma once

#include "d3d11.h"
#include "..\Common\TRM_utils.h"
#include "ViewProjection.h"
#include "Button.h"
#include "..\Graphics\Spatial\SpatialObject.h"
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

	//void Enable(long long currenttime);
	bool Enabled();
	virtual long long Show(long long currenttime); //These functions need to be virtual for overloading in ParentNode
	virtual long long Hide(long long currenttime); //These functions need to be virtual for overloading in ParentNode

	virtual void SetChildrenDisplayed(bool display_children) {};  //These functions need to be virtual for overloading in ParentNode
	virtual bool AllChildrenDisabled() { return true; }  //These functions need to be virtual for overloading in ParentNode
	virtual bool ChildrenDisplayed() { return false; } //These functions need to be virtual for overloading in ParentNode
	//virtual void EnableChildren(long long currenttime) {}; //Empty function filled by derived "ParentNode" class
	virtual long long  ShowChildren(long long currenttime) { return currenttime; }; //Empty function filled by derived "ParentNode" class
	virtual long long  HideChildren(long long currenttime) { return currenttime; }; //Empty function filled by derived "ParentNode" class
	virtual void Format(float angle_between) {};  //Empty function filled by derived "ParentNode" class

	void Update(long long currenttime, SpatialObject* parent_anchor, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance);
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

	bool render_transitioning = false;
	bool fading_out = true;
	float last_alpha = 0.0f;
	float start_alpha = 0.0f;
	long long transition_start_time = 0;
	long long transition_stop_time = 0;
	const long long transition_length = 150E4; //1E4 is a ms
	void UpdateAlpha(long long currenttime);
};

//This is a node that can have children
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

	long long Show(long long currenttime);
	long long Hide(long long currenttime);

	void Update(long long currenttime, PerspectiveTransform* headview);

	//A parent node handles the button action of its own button to display its children
	void ButtonAction(long long currenttime, Button* button);

	bool AllChildrenDisabled();
	bool ChildrenDisplayed();
	//void EnableChildren(long long currenttime);
	void SetChildrenDisplayed(bool display_children);
	long long ShowChildren(long long currenttime);
	long long HideChildren(long long currenttime);
	long long  HideNeices(long long currenttime, ParentNode* calling_child); //returns true if all are already hidden

protected:
	bool children_displayed = false;
	ParentNode* parent;
};

//This is the origin node for an entire menu.
class OriginNode :
	public ParentNode
{
public:
	long long Show(long long currenttime);
	void Update(long long currenttime, PerspectiveTransform * headview);
};

class MedicalVolumeMenu : public OriginNode
{	
public:
	void InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
	void Test(long long currenttime);
};

class ImageStreamMenu : public OriginNode
{
public:
	void InitializeImageStreamMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor, ButtonHandler* ui);
	void ModeChange(ButtonType type);
private:
	std::map<ButtonType, Button*> mode_group;
};