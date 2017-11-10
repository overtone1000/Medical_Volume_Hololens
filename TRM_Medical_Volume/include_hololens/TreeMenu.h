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
	void SetModelRotationAxis(float clockface_angle);
	void AddNode(MenuNode* newnode);
	void Update(long long currenttime, PerspectiveTransform *pt);
	void Render(ID3D11DeviceContext * deviceContext);

	void Show();
	void Hide();

private:
	void Update(long long currenttime, PerspectiveTransform * headview, float total_displacement_from_anchor, float head_to_anchor_distance);
	SpatialObject* anchor;
	//bool button_initialized = false;
	bool enabled = false;
	Button this_node_button;
	XMVECTOR rotation_axis;
	std::vector<MenuNode*> children;

	static const XMVECTORF32 model_up;
	static const XMFLOAT3 model_up_f3;
};

class MedicalVolumeMenu : public MenuNode
{	
public:
	MedicalVolumeMenu();
	~MedicalVolumeMenu();
	void InitializeVolumeMenu(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection * view_projection, SpatialObject* anchor);
};