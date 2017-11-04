#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <DXMathHelper.h>

using namespace DirectX;

class ViewTransform
{
private :
	XMFLOAT3 position = XMFLOAT3(0, 0, 0);
	XMFLOAT3 forward = XMFLOAT3(0, 0, 1);
	XMFLOAT3 up = XMFLOAT3(0, 1, 0);

	XMMATRIX view_transform;
	XMMATRIX inverse_view_transform;

public:
	ViewTransform(XMFLOAT3 position, XMFLOAT3 forward, XMFLOAT3 up);
	~ViewTransform();
	void Update(XMFLOAT3 position, XMFLOAT3 forward, XMFLOAT3 up);
	XMMATRIX GetViewTransform();
	XMMATRIX GetInverseViewTransform();
};

class Transform_Transition
{
public:
	
	struct View
	{
		XMFLOAT3 forward = XMFLOAT3(0, 0, 1);
		XMFLOAT3 up =XMFLOAT3(0,1,0);
	};
	
	struct TransformParameters
	{
		XMFLOAT3 position = XMFLOAT3(0, 0, 1);
		ViewTransform head;
		ViewTransform orientation;
	};

	struct TransformState
	{
		TransformParameters transform;
		long long  time = 0;
	};
	Transform_Transition();
	void Initialize(TransformState state);
	bool TransitionFinished();
	TransformState CurrentTransform(long long  thistime);
	void Update_StartTransition(long long thistime, long long transitiontime, TransformParameters transform);
	void Update_NoTransition(TransformParameters transform);
	TransformState FinalState();
	static bool ParametersValid(TransformParameters par);
private:
	TransformState TransformInterpolation(long long thistime);
	bool transition_finished = false;
	TransformState start;
	TransformState stop;
};

