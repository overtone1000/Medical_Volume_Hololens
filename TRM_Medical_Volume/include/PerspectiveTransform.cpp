#include "pch.h"
#include "PerspectiveTransform.h"

void PerspectiveTransform::Calculate()
{
	XMVECTOR position_vec = XMLoadFloat3(&perspective_origin);
	XMVECTOR forward_vec = XMLoadFloat3(&forward);
	XMVECTOR up_vec = XMLoadFloat3(&up);
	
	perspectiveTransform = XMMatrixLookAtRH(position_vec, forward_vec, up_vec);
	inverse_PerspectiveTransform = XMMatrixInverse(nullptr, perspectiveTransform);

	XMFLOAT3 zero(0, 0, 0);
	XMVECTOR zer = XMLoadFloat3(&zero);
	rotationTransform = XMMatrixLookAtRH(zer, forward_vec, up_vec);
	inverse_rotationTransform = XMMatrixInverse(nullptr, rotationTransform);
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
	Calculate();
}
