#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "PanelModel.h"

class Button : public IntersectableObject
{
public:
	Button();
	~Button();
	void InitializeButton(ID3D11Device * device);
	void ReleaseResources();
	void Update(long long currenttime, XMFLOAT3 head_position, XMFLOAT3 gaze_direction);
	void Render(ID3D11DeviceContext* deviceContext);
protected:
	bool rendering_enabled = true;
	bool initialized = false;
};