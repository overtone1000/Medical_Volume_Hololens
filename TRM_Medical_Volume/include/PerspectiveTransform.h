#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <DXMathHelper.h>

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
	XMFLOAT3 perspective_origin = { 0,0,0 };
	XMFLOAT3 forward = { 0, 0, 1 };
	XMFLOAT3 up = { 0, -1, 0 };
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
	//Set the perspective and calculate the transforms
	void Set(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up);
};

