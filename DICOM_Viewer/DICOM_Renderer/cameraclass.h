#ifndef _CAMERACLASS_H_
#define _CAMERACLASS_H_

#include <directxmath.h>
#include "DXMathHelper.h"
#include "..\Common\TRM_utils.h"
using namespace DirectX;

//could be combined into the graphics class

class CameraClass
{
public:
	CameraClass();
	CameraClass(const CameraClass&);
	~CameraClass();

	void SetView(float distance, XMFLOAT3 focalpoint, float Pitch, float Yaw, float Roll);
	void GetViewMatrix(XMMATRIX&);

private:
	XMMATRIX m_viewMatrix;
};

#endif