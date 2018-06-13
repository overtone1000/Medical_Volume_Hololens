#include "pch.h"
#include "SpatialObject.h"

void SpatialObject::InitializeSpatialObject(ID3D11Device * device, XMFLOAT3 center, float radius)
{
	SetObjectCenter(center);
	SetObjectUnscaledRadius(radius);
	//Create the dynamic model-world transform buffer
	if (m_modelworldtransformbuffer != nullptr)
	{
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}
	const CD3D11_BUFFER_DESC constantBufferDesc_position(sizeof(dtransforms_for_shaders), D3D11_BIND_CONSTANT_BUFFER);
	HRESULT h = device->CreateBuffer(&constantBufferDesc_position, nullptr, &m_modelworldtransformbuffer);
	if (h != S_OK)
	{
		TRM::Output::debug("Model world transform buffer creation error.");
	}

	//Initialize transitioner to whatever it's previous final state was
	transitioner.Initialize(&(transitioner.FinalState()));
	//UpdateCurrentTime(transitioner.FinalState().time);
}

void SpatialObject::ReleaseResources()
{
	if (m_modelworldtransformbuffer) {
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}
}

ID3D11Buffer ** SpatialObject::ModelWorldTransformBuffer()
{
	return &m_modelworldtransformbuffer;
}

bool SpatialObject::UpdateSpatialBuffer(ID3D11DeviceContext * deviceContext)
{
	//Load the current position_transform into the buffer
	//TRM::Output::debug("Updating spatial buffer.");
	if (update_transform_buffer)
	{
		//TRM::Output::debug("Updating transform buffer.");
		deviceContext->UpdateSubresource(m_modelworldtransformbuffer, 0, nullptr, &dtransforms_for_shaders, 0, 0);
		update_transform_buffer = false;
	}

	return true;
}

void SpatialObject::UpdateCurrentTime(long long  currenttime, PerspectiveTransform* head_perspective)
{
	if (perspective_locked)
	{
		Transform_Transition::TransformParameters params = transitioner.FinalState().transform;
		params.head_view_when_positioned = *head_perspective;

		//Change this so that it doesn't rotate with the head. This has the problem of using head_to_object before it's updated, but this will just cause a little lag.
		params.head_view_when_positioned.Set(head_perspective->GetOrigin(), HeadToObject(), TRM::DXMathHelper::xmfloat3_component_multiply(TRM::DXMathHelper::Constants::RightHandedCoordinateSystem::up,-1.0f));
		transitioner.Update_ChangeFinalState(&params);
	}

	if (!transitioner.TransitionFinished())
	{
		if (perspective_locked_transition_flag)
		{
			Transform_Transition::TransformState ts = transitioner.CurrentTransform();
			ts.transform.SetFromPerspective(head_perspective);

			//transitioner.Update_ChangeStartState(currenttime, 10000000, &(ts.transform));
			//transitioner.Update_ChangeFinalState(&(ts.transform));
			transitioner.Update_NoTransition(&(ts.transform));
			
			perspective_locked_transition_flag = false;
		}

		transitioner.Update(currenttime);
		current_transition_state = transitioner.CurrentTransform();
		
		if (!Transform_Transition::ParametersValid(&current_transition_state.transform))
		{
			TRM::Output::debug("Invalid transform.");
			return;
		}

		//TRM::Output::debug("Orientation Forward: " + TRM::DXMathHelper::xmfloat3_tostring(current_state.transform.inherent_model_rotation.forward));
		//TRM::Output::debug("Orientation Up: " + TRM::DXMathHelper::xmfloat3_tostring(current_state.transform.inherent_model_rotation.up));
		//TRM::Output::debug("Camera Forward: " + TRM::DXMathHelper::xmfloat3_tostring(current_state.transform.camera.forward));
		//TRM::Output::debug("Camera Up: " + TRM::DXMathHelper::xmfloat3_tostring(current_state.transform.camera.up));

		XMFLOAT3 inverse_center = TRM::DXMathHelper::xmfloat3_component_multiply(object_center, -1.0f);

		const XMMATRIX translation_to_modelcenter = XMMatrixTranslationFromVector(XMLoadFloat3(&(inverse_center)));
		const XMMATRIX worldTranslation = XMMatrixTranslationFromVector(XMLoadFloat3(&(current_transition_state.transform.position)));

		//TRM::Output::debug("World translation is " + TRM::Strings::tostring(current_state.transform.position.x) + ", " +	TRM::Strings::tostring(current_state.transform.position.y) + ", " + TRM::Strings::tostring(current_state.transform.position.z));

		//Would be nice to eventually replace rotation transforms with perspective transforms by substituting model position and inverse position into the perspectivetransforms...
		XMMATRIX modelTransform;
		XMMATRIX cameraDeRotation;
		modelTransform = current_transition_state.transform.inherent_model_rotation.GetPerspectiveTransform();
		XMMATRIX scalingTransform = XMMatrixScaling(scale_ratio, scale_ratio, scale_ratio);
		cameraDeRotation = current_transition_state.transform.head_view_when_positioned.GetInverseRotationTransform();

		XMMATRIX objecttoworldTransform;
		objecttoworldTransform = XMMatrixMultiply(translation_to_modelcenter, modelTransform);
		objecttoworldTransform = XMMatrixMultiply(objecttoworldTransform, scalingTransform);
		objecttoworldTransform = XMMatrixMultiply(objecttoworldTransform, cameraDeRotation);
		objecttoworldTransform = XMMatrixMultiply(objecttoworldTransform, worldTranslation); //Now translate within space after rotation around the center


		dtransforms_for_DXfunctions.objectToWorld = objecttoworldTransform;
		dtransforms_for_shaders.objectToWorld = XMMatrixTranspose(dtransforms_for_DXfunctions.objectToWorld);
		dtransforms_for_DXfunctions.worldToObject = XMMatrixInverse(nullptr, objecttoworldTransform);
		dtransforms_for_shaders.worldToObject = XMMatrixTranspose(dtransforms_for_DXfunctions.worldToObject);

		XMMATRIX normalTransform;
		normalTransform = XMMatrixMultiply(modelTransform, cameraDeRotation);
		dtransforms_for_DXfunctions.objectToWorld_normal = normalTransform;
		dtransforms_for_shaders.objectToWorld_normal = XMMatrixTranspose(dtransforms_for_DXfunctions.objectToWorld_normal);
		dtransforms_for_DXfunctions.worldToObject_normal = XMMatrixInverse(nullptr, normalTransform);
		dtransforms_for_shaders.worldToObject_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, dtransforms_for_DXfunctions.worldToObject_normal));

		update_transform_buffer = true;
	}

	//Store the vector from the head to the object. This needs to happen every frame.
	UpdateHeadToObject(head_perspective->GetOrigin());
}

XMFLOAT3 SpatialObject::GetObjectCenter()
{
	return object_center;
}

void SpatialObject::SetObjectCenter(XMFLOAT3 center)
{
	object_center = center;
}

float SpatialObject::GetObjectScaledRadius()
{
	return object_radius*scale_ratio;
}

void SpatialObject::SetObjectUnscaledRadius(float r)
{
	object_radius = r;
}

XMFLOAT3 SpatialObject::GetNextPosition()
{
	return transitioner.FinalState().transform.position;
}

void SpatialObject::UpdateHeadToObject(XMFLOAT3 head_position)
{
	head_to_object = TRM::DXMathHelper::xmfloat3_component_subtract(current_transition_state.transform.position, head_position);
}

XMFLOAT3 SpatialObject::HeadToObject()
{
	return head_to_object;
}

void SpatialObject::SetPerspectiveLock(bool lock_to_head)
{
	perspective_locked = lock_to_head;
	if (lock_to_head)
	{
		perspective_locked_transition_flag = true;
	}
}

void SpatialObject::AdjustScale(float scale_adjustment_factor)
{
	SetScaleFactor(scale_adjustment_factor*scale_ratio);
}

void SpatialObject::SetScaleFactor(float scalefactor)
{
	if (scalefactor < 0)
	{
		scale_ratio = 0;
	}
	else
	{
		scale_ratio = scalefactor;
	}
	transitioner.ForceAnUpdate();
}

void SpatialObject::SaveScaleFactor()
{
	saved_scale_ratio = scale_ratio;
}

void SpatialObject::LoadScaleFactor()
{
	SetScaleFactor(saved_scale_ratio);
}

void SpatialObject::RestoreDefaultScaleFactor()
{
	SetScaleFactor(default_scale_ratio);
}

void SpatialObject::SetDefaultScaleFactor(float default_scale)
{
	default_scale_ratio = default_scale;
}

void SpatialObject::SetPosition_NoTransition(DirectX::XMFLOAT3 position)
{
	//TRM::Output::debug("Position set without transition.");
	Transform_Transition::TransformState new_state = GetCurrentTransform();
	new_state.transform.position = position;
	transitioner.Update_NoTransition(&new_state.transform);
}

void SpatialObject::SetPosition_1secTransition(DirectX::XMFLOAT3 position, long long time)
{
	//TRM::Output::debug("Position set with 1 second transition transition.");
	SpatialObject::SetPosition_WithTransition(position, time, 10000000); //unit of time is 100 ns, so thiis is a 1 s transition
}

void SpatialObject::SetPosition_WithTransition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime)
{
	//TRM::Output::debug("Position set with custom transition.");
	Transform_Transition::TransformState new_state = GetCurrentTransform();
	new_state.transform.position = new_position;
	transitioner.Update_ChangeStartState(currenttime, transitiontime, &new_state.transform);
	//UpdateCurrentTime(currenttime);
}

void SpatialObject::SetTransform(Transform_Transition::TransformParameters * new_transform)
{
	//TRM::Output::debug("Transform set without transition.");
	transitioner.Update_ChangeStartState(0,0,new_transform);
	//UpdateCurrentTime(0);
}

void SpatialObject::SetTransform_1secTransition(Transform_Transition::TransformParameters * new_transform, long long  starttime)
{
	//TRM::Output::debug("Transform set with 1 second transition.");
	transitioner.Update_ChangeStartState(starttime, 10000000, new_transform);
	//UpdateCurrentTime(0);
}

void SpatialObject::SetTransform(Transform_Transition::TransformParameters* new_transform, long long  currenttime, long long  transitiontime)
{
	//TRM::Output::debug("Transform set with custom transition.");
	transitioner.Update_ChangeStartState(currenttime, transitiontime, new_transform);
	//UpdateCurrentTime(currenttime);
}

Transform_Transition::TransformState SpatialObject::GetCurrentTransform()
{
	return current_transition_state;
}

Transform_Transition::TransformState SpatialObject::GetFinalTransform()
{
	return transitioner.FinalState();
}

void SpatialObject::ChangeTransformFinalState(Transform_Transition::TransformParameters* parameters)
{
	//TRM::Output::debug("Final transform set manually.");
	transitioner.Update_ChangeFinalState(parameters);

}
