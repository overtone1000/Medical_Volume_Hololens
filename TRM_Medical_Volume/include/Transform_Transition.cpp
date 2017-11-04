#include "pch.h"
#include "Transform_Transition.h"


Transform_Transition::Transform_Transition()
{
	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.position = XMFLOAT3(0,0,0);
	initialstate.transform.inherent_model_rotation.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.inherent_model_rotation.up = XMFLOAT3(0, 1, 0);
	initialstate.transform.current_head_view.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.current_head_view.up = XMFLOAT3(0, 1, 0);

	this->start = initialstate;
	this->stop = initialstate;
}

void Transform_Transition::Initialize(TransformState state)
{
	this->start = state;
	this->stop = state;
}

bool Transform_Transition::TransitionFinished()
{
	return transition_finished;
}

Transform_Transition::TransformState Transform_Transition::CurrentTransform(long long thistime)
{
	if (transition_finished)
	{
		return stop;
	}
	else
	{
		transition_finished = thistime >= stop.time;

		//std::string deb = "Transition in progress.\n";
		//deb += "Current time = " + TRM_utils::tostring(thistime) + "\n";
		//deb += "Start time   = " + TRM_utils::tostring(start.time) + "\n";
		//deb += "Stop time    = " + TRM_utils::tostring(stop.time) + "\n";
		//deb += "Remaining time = " + TRM_utils::tostring(stop.time-thistime) + "\n";

		//TRM_utils::debug(deb);

		return TransformInterpolation(thistime);
	}
}

void Transform_Transition::Update_StartTransition(long long thistime, long long transitiontime, Transform_Transition::TransformParameters transform)
{
	//TRM_utils::debug("Transform transition started.");
	if (transition_finished)
	{
		this->start.transform = this->stop.transform;
		this->start.time = thistime;
	}
	else
	{
		this->start = TransformInterpolation(thistime);
	}

	this->stop.time = thistime + transitiontime;
	this->stop.transform = transform;

	transition_finished = false;
}

void Transform_Transition::Update_NoTransition(TransformParameters transform)
{
	this->start.transform = transform;
	this->stop.transform = transform;
	transition_finished = true;
}

Transform_Transition::TransformState Transform_Transition::FinalState()
{
	return stop;
}

bool Transform_Transition::ParametersValid(TransformParameters par)
{
	if (DXMathHelper::xmfloat3_length(par.current_head_view.forward) == 0) { return false; }
	if (DXMathHelper::xmfloat3_length(par.current_head_view.up) == 0) { return false; }
	if (DXMathHelper::xmfloat3_length(par.inherent_model_rotation.forward) == 0) { return false; }
	if (DXMathHelper::xmfloat3_length(par.inherent_model_rotation.up) == 0) { return false; }
	XMFLOAT3 cross;
	DXMathHelper::xmfloat3_cross(par.current_head_view.forward, par.current_head_view.up, &cross);
	if (DXMathHelper::xmfloat3_length(cross) == 0) { return false; }
	DXMathHelper::xmfloat3_cross(par.inherent_model_rotation.forward, par.inherent_model_rotation.up, &cross);
	if (DXMathHelper::xmfloat3_length(cross) == 0) { return false; }
	return true;
}

Transform_Transition::TransformState Transform_Transition::TransformInterpolation(long long thistime)
{
	TransformState retval;
	float along = (float)(thistime - start.time) / (float)(stop.time - start.time);
	if (along > 1.0f) { along = 1.0f; }
	else if (along < 0.0f) { along = 0.0f; }
	else if (start.time == stop.time) { along = 1.0f; }

	//TRM_utils::debug("Along=" + TRM_utils::tostring((float)along));
	along = (float)((sin(along*DXMathHelper::PI - DXMathHelper::PI / 2.0) + 1.0) / 2.0);
	//TRM_utils::debug("SinAlong=" + TRM_utils::tostring((float)along));

	//TRM_utils::debug("This  =" + TRM_utils::tostring(thistime));
	//TRM_utils::debug("Stop  =" + TRM_utils::tostring(stop.time));
	//TRM_utils::debug("Start =" + TRM_utils::tostring(start.time));


	retval.transform.position = DXMathHelper::xmfloat3_lerp(start.transform.position, stop.transform.position, along);
	retval.transform.current_head_view.forward = DXMathHelper::xmfloat3_lerp(start.transform.current_head_view.forward, stop.transform.current_head_view.forward, along);
	retval.transform.current_head_view.up = DXMathHelper::xmfloat3_lerp(start.transform.current_head_view.up, stop.transform.current_head_view.up, along);
	retval.transform.inherent_model_rotation.forward = DXMathHelper::xmfloat3_lerp(start.transform.inherent_model_rotation.forward, stop.transform.inherent_model_rotation.forward, along);
	retval.transform.inherent_model_rotation.up = DXMathHelper::xmfloat3_lerp(start.transform.inherent_model_rotation.up, stop.transform.inherent_model_rotation.up, along);
	retval.time = thistime;

	return retval;
}