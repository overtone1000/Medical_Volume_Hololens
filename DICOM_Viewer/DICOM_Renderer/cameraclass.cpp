////////////////////////////////////////////////////////////////////////////////
// Filename: cameraclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "cameraclass.h"

CameraClass::CameraClass()
{
	SetView(5.0, XMFLOAT3(0, 0, 0), 0, 0, 0);
}


CameraClass::CameraClass(const CameraClass& other)
{
}


CameraClass::~CameraClass()
{
}

void CameraClass::SetView(float distance, XMFLOAT3 focalpoint, float Pitch, float Yaw, float Roll)
{
	//First, do displacement from the origin
	XMFLOAT3 v_displaced(0.0,0.0,-distance);
	XMFLOAT3 v_up(0.0,1.0,0.0);

	XMVECTOR v_displaced_v = XMLoadFloat3(&v_displaced);
	XMVECTOR v_up_v = XMLoadFloat3(&v_up);

	//Make quaternion
	XMFLOAT3 axes[3];
	axes[0] = XMFLOAT3(1.0, 0.0, 0.0);
	axes[1] = XMFLOAT3(0.0, 1.0, 0.0);
	axes[2] = XMFLOAT3(0.0, 0.0, 1.0);
	XMVECTOR axes_v[3];
	for (int n = 0; n <= 2; n++)
	{
		axes_v[n]=XMLoadFloat3(&axes[n]);
	}
	
	float angles[3];
	angles[0] = Pitch;
	angles[1] = Yaw;
	angles[2] = Roll;
	XMMATRIX rotations[3];
	for (int n = 0; n <= 2; n++)
	{
		rotations[n] = XMMatrixRotationNormal(axes_v[n], angles[n]);
	} 
	
	XMMATRIX sumrotation;
	sumrotation = XMMatrixMultiply(rotations[0], rotations[1]);
	sumrotation = XMMatrixMultiply(rotations[2], sumrotation);

	//Perform rotation before moving away from the origin
	XMFLOAT3 v_rotated = TRM::DXMathHelper::Transform(v_displaced, &sumrotation);
	XMFLOAT3 v_up_rotated = TRM::DXMathHelper::Transform(v_up, &sumrotation);
	//XMVECTOR v_rotated_v = XMVector3Rotate(v_displaced_v, sumrotation);
	//XMFLOAT3 v_rotated;
	//XMStoreFloat3(&v_rotated, v_rotated_v);
	
	//Also need to rotate the up vector
	//XMVECTOR v_up_rotated_v = XMVector3Rotate(v_up_v, quaternion);

	//Now for the final camera position
	XMFLOAT3 v_position = TRM::DXMathHelper::xmfloat3_component_add(v_rotated, focalpoint);

	// Setup the vector that points upwards.
	

	XMVECTOR v_position_v = XMLoadFloat3(&v_position);

	XMVECTOR v_viewdirection_v = XMLoadFloat3(&focalpoint);

	XMVECTOR v_up_rotated_v = XMLoadFloat3(&v_up_rotated);

	// Finally create the view matrix from the three updated vectors.
	m_viewMatrix = XMMatrixLookAtLH(v_position_v, v_viewdirection_v, v_up_rotated_v);
	//TRM::odprintf("Finished creating lookat matrix.");
	return;
}


void CameraClass::GetViewMatrix(XMMATRIX& viewMatrix)
{
	viewMatrix = m_viewMatrix;
	return;
}