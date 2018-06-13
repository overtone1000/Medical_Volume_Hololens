#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include "..\D3D\TRM_D3D.h"

using namespace DirectX;

class PerspectiveTransform
{
public:
	PerspectiveTransform();
	~PerspectiveTransform();
	PerspectiveTransform(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up);
	/*
	This class isn't designed to deliver matrices to the graphics pipeline, but is instead
	to consolidate matrix math regarding positioning objects in the
	3D space with respect to the users head_view_when_positioned position and 
	*/
private:
	static const XMVECTOR zero;
	XMFLOAT3 perspective_origin = TRM::DXMathHelper::Constants::Universal::origin;
	XMFLOAT3 forward = TRM::DXMathHelper::Constants::RightHandedCoordinateSystem::forward;
	XMFLOAT3 up = TRM::DXMathHelper::Constants::RightHandedCoordinateSystem::up;
	XMMATRIX perspectiveTransform=XMMatrixIdentity();
	XMMATRIX inverse_PerspectiveTransform = XMMatrixIdentity();
	XMMATRIX rotationTransform = XMMatrixIdentity();
	XMMATRIX inverse_rotationTransform = XMMatrixIdentity();
	void CalculateTransforms();
public:
	XMMATRIX GetPerspectiveTransform();
	XMMATRIX GetInversePerspectiveTransform();
	XMMATRIX GetRotationTransform();
	XMMATRIX GetInverseRotationTransform();
	XMFLOAT3 GetOrigin();
	XMFLOAT3 GetForward();
	XMFLOAT3 GetUp();
	XMVECTOR GetRightVector();
	//Set the fovprojection_to_viewport and calculate the transforms
	void Set(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up);
};

