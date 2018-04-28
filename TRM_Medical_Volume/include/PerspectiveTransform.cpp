#include "pch.h"
#include "PerspectiveTransform.h"

const XMVECTOR PerspectiveTransform::zero = { 0,0,0 };

PerspectiveTransform::PerspectiveTransform()
{
}

PerspectiveTransform::~PerspectiveTransform()
{
}

PerspectiveTransform::PerspectiveTransform(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up)
{
	Set(origin, forward, up);
}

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

XMVECTOR PerspectiveTransform::GetRightVector()
{
	XMVECTOR f = XMLoadFloat3(&forward);
	XMVECTOR u = XMLoadFloat3(&up);
	XMVECTOR retval = XMVector3Cross(f, u);
	return retval;
}

void PerspectiveTransform::Set(XMFLOAT3 origin, XMFLOAT3 forward, XMFLOAT3 up)
{
	this->perspective_origin = origin;
	this->forward = forward;
	this->up = up;
	CalculateTransforms();
}