#include "pch.h"
#include "Transform_Transition.h"


Transform_Transition::Transform_Transition()
{
	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.inherent_model_rotation.Set(XMFLOAT3(0, 0, 0), XMFLOAT3(0, 0, 1), XMFLOAT3(0, 1, 0));
	initialstate.transform.head_view_when_positioned.Set(XMFLOAT3(0, 0, 0), XMFLOAT3(0, 0, 1), XMFLOAT3(0, 1, 0));

	this->start = initialstate;
	this->stop = initialstate;
}

void Transform_Transition::Initialize(TransformState* state)
{
	this->start = *state;
	this->stop = *state;
}

bool Transform_Transition::TransitionFinished()
{
	return transition_finished;
}

void Transform_Transition::ForceAnUpdate()
{
	transition_finished = false;
}

void Transform_Transition::Update(long long thistime)
{
	if (!transition_finished)
	{
		//Finish the transition if the current time is equal to or after the start time, but also if the time is before the start time. This indicates bad times being sent to the function, so just finish the transition if this happens.
		transition_finished = (thistime >= stop.time || thistime < start.time);

		/*
		std::string deb = "Transition in progress.\n";
		deb += "Current time = " + TRM::Strings::tostring(thistime) + "\n";
		deb += "Start time   = " + TRM::Strings::tostring(start.time) + "\n";
		deb += "Stop time    = " + TRM::Strings::tostring(stop.time) + "\n";
		deb += "Remaining time = " + TRM::Strings::tostring(stop.time-thistime) + "\n"
		TRM::Output::debug(deb);
		*/

		if (transition_finished)
		{
			start = stop; //Do this to prevent any future problematic calls to Update (for example, if "thistime" is incorrect) from causing the transition to erroneously repeat.
			current_transform = stop;
		}
		else
		{
			current_transform = TransformInterpolation(thistime);
		}
	}
}

Transform_Transition::TransformState Transform_Transition::CurrentTransform()
{
	return current_transform;
}

void Transform_Transition::Update_ChangeStartState(long long thistime, long long transitiontime, TransformParameters* transform)
{
	//TRM::Output::debug("Transform transition started.");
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
	this->stop.transform = *transform;

	transition_finished = false;
}

void Transform_Transition::Update_NoTransition(TransformParameters* transform)
{
	this->start.transform = *transform;
	this->stop.transform = *transform;
	current_transform.transform = *transform;
	transition_finished = true;
}

void Transform_Transition::Update_ChangeFinalState(TransformParameters* transform)
{
	this->stop.transform = *transform;
	transition_finished = false;
}

Transform_Transition::TransformState Transform_Transition::FinalState()
{
	return stop;
}

bool Transform_Transition::ParametersValid(TransformParameters* par)
{
	if (TRM::DXMathHelper::xmfloat3_length(par->head_view_when_positioned.GetForward()) == 0) { return false; }
	if (TRM::DXMathHelper::xmfloat3_length(par->head_view_when_positioned.GetUp()) == 0) { return false; }
	if (TRM::DXMathHelper::xmfloat3_length(par->inherent_model_rotation.GetForward()) == 0) { return false; }
	if (TRM::DXMathHelper::xmfloat3_length(par->inherent_model_rotation.GetUp()) == 0) { return false; }
	XMFLOAT3 cross;
	TRM::DXMathHelper::xmfloat3_cross(par->head_view_when_positioned.GetForward(), par->head_view_when_positioned.GetUp(), &cross);
	if (TRM::DXMathHelper::xmfloat3_length(cross) == 0) { return false; }
	TRM::DXMathHelper::xmfloat3_cross(par->inherent_model_rotation.GetForward(), par->inherent_model_rotation.GetUp(), &cross);
	if (TRM::DXMathHelper::xmfloat3_length(cross) == 0) { return false; }
	return true;
}

Transform_Transition::TransformState Transform_Transition::TransformInterpolation(long long thistime)
{
	TransformState retval;
	float along = (float)(thistime - start.time) / (float)(stop.time - start.time);
	if (along > 1.0f) { along = 1.0f; }
	else if (along < 0.0f) { along = 0.0f; }
	else if (start.time == stop.time) { along = 1.0f; }

	//TRM::Output::debug("Along=" + TRM::Strings::tostring((float)along));
	along = (float)((sin(along*TRM::DXMathHelper::Constants::Universal::PI - TRM::DXMathHelper::Constants::Universal::PI / 2.0) + 1.0) / 2.0);
	//TRM::Output::debug("SinAlong=" + TRM::Strings::tostring((float)along));

	//TRM::Output::debug("This  =" + TRM::Strings::tostring(thistime));
	//TRM::Output::debug("Stop  =" + TRM::Strings::tostring(stop.time));
	//TRM::Output::debug("Start =" + TRM::Strings::tostring(start.time));


	retval.transform.position = TRM::DXMathHelper::xmfloat3_lerp(start.transform.position, stop.transform.position, along);
	retval.transform.head_view_when_positioned.Set(
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.head_view_when_positioned.GetOrigin(), stop.transform.head_view_when_positioned.GetOrigin(), along),
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.head_view_when_positioned.GetForward(), stop.transform.head_view_when_positioned.GetForward(), along),
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.head_view_when_positioned.GetUp(), stop.transform.head_view_when_positioned.GetUp(), along)
		);
	retval.transform.inherent_model_rotation.Set(
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.inherent_model_rotation.GetOrigin(), stop.transform.inherent_model_rotation.GetOrigin(), along),
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.inherent_model_rotation.GetForward(), stop.transform.inherent_model_rotation.GetForward(), along),
		TRM::DXMathHelper::xmfloat3_lerp(start.transform.inherent_model_rotation.GetUp(), stop.transform.inherent_model_rotation.GetUp(), along)
		);
	retval.time = thistime;

	return retval;
}

void Transform_Transition::TransformParameters::SetFromPerspective(PerspectiveTransform* head_perspective)
{
	//Get the new values from the head position PerspectiveTransform
	XMVECTOR new_forward = XMLoadFloat3(&(head_perspective->GetForward()));
	XMVECTOR new_up = XMLoadFloat3(&(head_perspective->GetUp()));

	XMMATRIX current_headview = head_view_when_positioned.GetRotationTransform();
	XMMATRIX current_inherent = inherent_model_rotation.GetInverseRotationTransform();
	
	//Sum up the rotations from the headview at positioning and the inherent model rotation into one matrix.
	XMMATRIX current_aggregate = XMMatrixMultiply(current_headview, current_inherent);

	//Perform these rotations on the new forward and new up vectors
	new_forward = XMVector3Transform(new_forward, current_aggregate);
	new_up = XMVector3Transform(new_up, current_aggregate);

	XMFLOAT3 new_forward_f3;
	XMStoreFloat3(&new_forward_f3, new_forward);
	XMFLOAT3 new_up_f3;
	XMStoreFloat3(&new_up_f3, new_up);

	//Set the new inherent model rotation with the rotated vectors
	inherent_model_rotation.Set(XMFLOAT3(0, 0, 0), new_forward_f3, new_up_f3);

	//But set the new head_view_when_positioned from the unrotated vectors
	head_view_when_positioned = *head_perspective;
}

void Transform_Transition::TransformParameters::Rotate(PerspectiveTransform* head_perspective, XMFLOAT3 roll_pitch_yaw)
{
	//Adjust the perspective using rotation and set the perspective from the rotated perspective.
	//Will need to create custom rotation matrices since this isn't a rollpitchyaw of the world with respect to the viewer, but of the object with respect to the viewer's perspective (i.e. don't want to reposition the object).
	//So, XMMatrixRotationRollPitchYaw function won't suffice.
	XMVECTOR up_vector = XMLoadFloat3(&(head_perspective->GetUp()));
	XMVECTOR forward_vector = XMLoadFloat3(&(head_perspective->GetForward()));
	XMMATRIX rotation_matrix = XMMatrixIdentity();
	if (roll_pitch_yaw.x != 0.0f)
	{
		XMMATRIX roll_matrix = XMMatrixRotationAxis(forward_vector, -roll_pitch_yaw.x);
		rotation_matrix = XMMatrixMultiply(rotation_matrix, roll_matrix);
	}
	if (roll_pitch_yaw.y != 0.0f)
	{
		XMMATRIX pitch_matrix = XMMatrixRotationAxis(head_perspective->GetRightVector(), roll_pitch_yaw.y);
		rotation_matrix = XMMatrixMultiply(rotation_matrix, pitch_matrix);
	}
	if (roll_pitch_yaw.z != 0.0f)
	{
		XMMATRIX yaw_matrix = XMMatrixRotationAxis(up_vector, -roll_pitch_yaw.z);
		rotation_matrix = XMMatrixMultiply(rotation_matrix, yaw_matrix);
	}

	//XMVECTOR new_model_up = XMVector3Transform(XMLoadFloat3(&(inherent_model_rotation.GetUp())), rotation_matrix);
	//XMVECTOR new_model_forward = XMVector3Transform(XMLoadFloat3(&(inherent_model_rotation.GetForward())), rotation_matrix);
	up_vector = XMVector3Transform(up_vector, rotation_matrix);
	forward_vector = XMVector3Transform(forward_vector, rotation_matrix);

	XMFLOAT3 new_up;
	XMFLOAT3 new_forward;

	//XMStoreFloat3(&new_up, new_model_up);
	//XMStoreFloat3(&new_forward, new_model_forward);
	XMStoreFloat3(&new_up, up_vector);
	XMStoreFloat3(&new_forward, forward_vector);

	//Set the new inherent model rotation with the rotated vectors
	//inherent_model_rotation.Set(inherent_model_rotation.GetOrigin(), new_forward, new_up);

	//Now just call SetFromPerspective with this rotated perspective.
	PerspectiveTransform new_pt;
	new_pt.Set(head_perspective->GetOrigin(), new_forward, new_up);
	SetFromPerspective(&new_pt);
	head_view_when_positioned = *head_perspective;
}
