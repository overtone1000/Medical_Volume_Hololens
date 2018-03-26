#include "pch.h"
#include "PerspectiveTransform.h"

const XMVECTOR PerspectiveTransform::zero = { 0,0,0 };

void PerspectiveTransform::CalculateTransforms()
{
	XMVECTOR v_forward = XMLoadFloat3(&forward);
	XMVECTOR v_up = XMLoadFloat3(&up);

	rotationTransform = XMMatrixLookAtRH(zero, v_forward, v_up);
	inverse_rotationTransform = XMMatrixInverse(nullptr, rotationTransform);

	XMVECTOR v_perspective_origin = XMLoadFloat3(&perspective_origin);
	XMVECTOR focus_vec = XMVectorAdd(v_perspective_origin, v_forward);

	perspectiveTransform = XMMatrixLookAtRH(v_perspective_origin, focus_vec, v_up);
	inverse_PerspectiveTransform = XMMatrixInverse(nullptr, perspectiveTransform);
}

XMMATRIX PerspectiveTransform::GetPerspectiveTransform()
{
	return perspectiveTransform;
}

XMMATRIX PerspectiveTransform::GetInversePerspectiveTransform()
{
	return inverse_PerspectiveTransform;
}

XMMATRIX PerspectiveTransform::GetRotationTransform()
{
	return rotationTransform;
}

XMMATRIX PerspectiveTransform::GetInverseRotationTransform()
{
	return inverse_rotationTransform;
}

XMFLOAT3 PerspectiveTransform::GetOrigin()
{
	return perspective_origin;
}

XMFLOAT3 PerspectiveTransform::GetForward()
{
	return forward;
}

XMFLOAT3 PerspectiveTransform::GetUp()
{
	return up;
}

void PerspectiveTransform::Set(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up)
{
	this->perspective_origin = origin;
	this->forward = forward;
	this->up = up;
	CalculateTransforms();
}

void PerspectiveTransform::SetInherentRotationFromPerspective(XMFLOAT3 perspective_origin, XMFLOAT3 perspective_forward, XMFLOAT3 perspective_up)
{
	XMVECTOR v_perspective_forward = XMLoadFloat3(&perspective_forward);
	XMVECTOR v_perspective_up = XMLoadFloat3(&perspective_up);

	XMVECTOR v_forward = XMLoadFloat3(&forward);
	XMVECTOR v_up = XMLoadFloat3(&up);

	XMMATRIX adjustmentTransform = XMMatrixLookAtRH(zero, v_perspective_forward, v_perspective_up);
	adjustmentTransform = XMMatrixInverse(nullptr, adjustmentTransform);
	//adjustmentTransform = XMMatrixMultiply(perspectiveTransform, adjustmentTransform);
	//adjustmentTransform = XMMatrixMultiply(inverse_PerspectiveTransform, adjustmentTransform);

	v_forward = XMVector3Transform(v_forward, adjustmentTransform);
	v_up = XMVector3Transform(v_up, adjustmentTransform);
	
	XMStoreFloat3(&forward, v_forward);
	XMStoreFloat3(&up, v_up);

	CalculateTransforms();

	//Set(XMFLOAT3(0,0,0),perspective_forward,perspective_up);
}
