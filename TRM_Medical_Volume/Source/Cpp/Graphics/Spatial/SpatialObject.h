#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "..\..\D3D\dxmathhelper.h"
#include "Transform_Transition.h"
#include "SpatialConfiguration.h"


using namespace DirectX;

/*This class encapsulates all objects that exist in a three-dimensional frame of reference.
It includes functions to transform the object into the frame of reference and to perform transitions in space using the Transform_Transition class.*/
class SpatialObject
{
public:
	ID3D11Buffer** ModelWorldTransformBuffer();

	//Mandatory functions for children
	void InitializeSpatialObject(ID3D11Device * device, XMFLOAT3 center, float radius);
	void ReleaseResources();
	bool UpdateSpatialBuffer(ID3D11DeviceContext* deviceContext); //call this at the end of the child's updatebuffers function (i.e. at the beginning of the child's Render function)
	void UpdateCurrentTime(long long  currenttime, PerspectiveTransform* head_perspective); //call this at the beginning of the child's update function
	//void UpdateCurrentTime(Transform_Transition::TransformState state); //call this at the beginning of the child's update function
	
	//Center functions
	XMFLOAT3 GetObjectCenter();
	void SetObjectCenter(XMFLOAT3 center);
	float GetObjectScaledRadius();
	void SetObjectUnscaledRadius(float r);

	//Transitioner functions
	void SetPosition_NoTransition(DirectX::XMFLOAT3 position);
	void SetPosition_1secTransition(DirectX::XMFLOAT3 position, long long starttime);
	void SetPosition_WithTransition(DirectX::XMFLOAT3 new_position, long long  starttime, long long  transitiontime);
	void SetTransform(Transform_Transition::TransformParameters* new_transform);
	void SetTransform_1secTransition(Transform_Transition::TransformParameters* new_transform, long long  starttime);
	void SetTransform(Transform_Transition::TransformParameters* new_transform, long long  starttime, long long  transitiontime);
	Transform_Transition::TransformState GetCurrentTransform();
	Transform_Transition::TransformState GetFinalTransform();
	void ChangeTransformFinalState(Transform_Transition::TransformParameters* parameters);
	XMFLOAT3 GetNextPosition();

	//Other
	void UpdateHeadToObject(XMFLOAT3 head_position);
	XMFLOAT3 HeadToObject();
	void SetPerspectiveLock(bool lock_to_head);

private:
	XMFLOAT3 head_to_object = XMFLOAT3(0,0,0);
	bool perspective_locked_transition_flag = false;
	bool perspective_locked = false;
	Transform_Transition::TransformState current_transition_state;

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct DynamicTransforms
	{
		XMMATRIX objectToWorld = XMMatrixIdentity();
		XMMATRIX objectToWorld_normal = XMMatrixIdentity();
		XMMATRIX worldToObject = XMMatrixIdentity();
		XMMATRIX worldToObject_normal = XMMatrixIdentity();
	};
	static_assert((sizeof(DynamicTransforms) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	
	DynamicTransforms dtransforms_for_shaders;

	//this only needs to be updated when changed
	bool update_transform_buffer = true;
	ID3D11Buffer* m_modelworldtransformbuffer = nullptr;

	XMFLOAT3 object_center=XMFLOAT3(0,0,0);
	float object_radius = 0.0f;

	Transform_Transition transitioner;

public:
	DynamicTransforms dtransforms_for_DXfunctions;

public:
	void AdjustScale(float scale_adjustment_factor);
	void SetScaleFactor(float new_scale_ratio);
	void SaveScaleFactor();
	void LoadScaleFactor();
	void RestoreDefaultScaleFactor();
	void SetDefaultScaleFactor(float default_scale);

private:
	float scale_ratio = 1.0f;
	float default_scale_ratio = 1.0f;
	float saved_scale_ratio = 1.0f;
};