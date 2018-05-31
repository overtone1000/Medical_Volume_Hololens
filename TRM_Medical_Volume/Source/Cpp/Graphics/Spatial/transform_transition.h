#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "..\..\D3D\dxmathhelper.h"
#include "..\Common\PerspectiveTransform.h"
using namespace DirectX;

class Transform_Transition
{
public:
	/*
	struct View
	{
		XMFLOAT3 forward = XMFLOAT3(0, 0, 1);
		XMFLOAT3 up =XMFLOAT3(0,1,0);
	};
	*/
	struct TransformParameters
	{
		XMFLOAT3 position = XMFLOAT3(0, 0, 1);
		PerspectiveTransform head_view_when_positioned;
		PerspectiveTransform inherent_model_rotation;

		/*Set the model rotation from the current head view
		This is most useful for adding the current head position to create a new inherent model rotation.*/
		void SetFromPerspective(PerspectiveTransform* head_perspective);
		void Rotate(PerspectiveTransform* head_perspective, XMFLOAT3 roll_pitch_yaw);
	};

	struct TransformState
	{
		TransformParameters transform;
		long long  time = 0;
	};
	Transform_Transition();
	void Initialize(TransformState* state);
	bool TransitionFinished();
	void ForceAnUpdate();
	void Update(long long thistime);
	TransformState CurrentTransform();
	void Update_ChangeStartState(long long thistime, long long transitiontime, TransformParameters* transform);
	void Update_NoTransition(TransformParameters* transform);
	void Update_ChangeFinalState(TransformParameters* transform);
	TransformState FinalState();
	static bool ParametersValid(TransformParameters* par);
private:
	TransformState current_transform;
	TransformState TransformInterpolation(long long thistime);
	bool transition_finished = false;
	TransformState start;
	TransformState stop;
};

