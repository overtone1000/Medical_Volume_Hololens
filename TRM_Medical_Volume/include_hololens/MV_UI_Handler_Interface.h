#pragma once

#include "DirectXMath.h"
#include "Transform_Transition.h"
#include "Medical_Structs.h"

using namespace Medical_Structs;

class MV_UI_Handler_Interface
{
public:
	enum MeshDisplayMode
	{
		None,
		DepthOnly,
		Wire,
		Solid
	};
	virtual void SetPosition(DirectX::XMFLOAT3 new_position, long long currenttime)=0;
	virtual void SetOrientation(DirectX::XMFLOAT3 new_position, Anatomic_Orientation orientation, Windows::Perception::People::HeadPose^ head, long long currenttime) = 0;
	virtual void SetMeshDisplayMode(MeshDisplayMode new_mode) = 0;
	virtual void TexturespaceDistanceDelta(float texturespacedistance_delta)=0;
	//virtual void ReorientSlice(long long currenttime, Windows::Perception::People::HeadPose^ head)=0;
	virtual void SetDisplayMode(Medical_Structs::DisplayMode mode) = 0;
	virtual void SetDefaultWindows() = 0;
	virtual void SetWindows(float Center, float Width) = 0;
	virtual void RunMC(float isosurface_value)=0;
	virtual bool Initialized() = 0;
	virtual void StartMeshRenderingTest() = 0;
};