#include "pch.h"
#include "SpatialModel.h"

const SpatialModel::Plane SpatialModel::plane_corner_indices[6] =
{
	{ 0,1,2 }, //Font
	{ 4,5,6 }, //Back
	{ 0,1,4 }, //Top
	{ 2,3,6 }, //Bottom
	{ 0,4,2 }, //Left
	{ 1,5,3 }, //Right
};

const XMFLOAT4 SpatialModel::texturespace_corners[8] =
{
	XMFLOAT4(0,0,0,1),
	XMFLOAT4(1,0,0,1),
	XMFLOAT4(0,1,0,1),
	XMFLOAT4(1,1,0,1),
	XMFLOAT4(0,0,1,1),
	XMFLOAT4(1,0,1,1),
	XMFLOAT4(0,1,1,1),
	XMFLOAT4(1,1,1,1)
};

const XMFLOAT4 SpatialModel::texturespace_center = XMFLOAT4(0.5, 0.5, 0.5, 1);

SpatialModel::SpatialParameters SpatialModel::texturespace_parameters;

SpatialModel::SpatialModel()
{
	texturespace_parameters.right_handed = false;
	texturespace_parameters.center = XMLoadFloat4(&SpatialModel::texturespace_center);
	for (int n = 0; n < 8; n++)
	{
		texturespace_parameters.corners[n] = XMLoadFloat4(&SpatialModel::texturespace_corners[n]);
	}
}

SpatialModel::~SpatialModel()
{
	ReleaseResources();
}

void SpatialModel::ReleaseResources()
{
	if (m_modelworldtransformbuffer) {
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}

	if (m_modeltexturetransformbuffer) {
		m_modeltexturetransformbuffer->Release();
		m_modeltexturetransformbuffer = nullptr;
	}
}

void SpatialModel::EnableRendering()
{
	rendering_enabled = true;
}

void SpatialModel::DisableRendering()
{
	rendering_enabled = false;
}

bool SpatialModel::RenderingEnabled()
{
	return rendering_enabled;
}

ID3D11Buffer ** SpatialModel::ModelTextureTransformBuffer()
{
	return &m_modeltexturetransformbuffer;
}

ID3D11Buffer ** SpatialModel::ModelWorldTransformBuffer()
{
	return &m_modelworldtransformbuffer;
}


bool SpatialModel::Intersected()
{
	return intersected;
}
float SpatialModel::IntersectionDistance()
{
	return intersectiondistance;
}

void SpatialModel::InitializeSpatialModel(ID3D11Device * device, ModelParameters model_parameters)
{
	//Save the model parameters
	this-> model_parameters = model_parameters;
	
	HRESULT h;

	//Create and initialize the immutable model-texture transform buffer
	if (m_modeltexturetransformbuffer != nullptr)
	{
		m_modeltexturetransformbuffer->Release();
		m_modeltexturetransformbuffer = nullptr;
	}
	CD3D11_BUFFER_DESC constantBufferDesc_transformbuffer;
	constantBufferDesc_transformbuffer.ByteWidth = sizeof(StaticTransforms);
	constantBufferDesc_transformbuffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constantBufferDesc_transformbuffer.Usage = D3D11_USAGE_IMMUTABLE;
	constantBufferDesc_transformbuffer.CPUAccessFlags = 0;// D3D11_CPU_ACCESS_FLAG::D3D11_CPU_ACCESS_WRITE;
	constantBufferDesc_transformbuffer.MiscFlags = 0;
	StaticTransforms td;
	td.textureToModelspace = XMMatrixTranspose(stransforms_for_DXfunctions.textureToModelspace);
	td.textureToModelspace_normal = XMMatrixTranspose(stransforms_for_DXfunctions.textureToModelspace_normal);
	td.modelToTexturespace = XMMatrixTranspose(stransforms_for_DXfunctions.modelToTexturespace);
	td.modelToTexturespace_normal = XMMatrixTranspose(stransforms_for_DXfunctions.modelToTexturespace_normal);
	td.model_dimensions[0] = model_parameters.voxelcounts[0];
	td.model_dimensions[1] = model_parameters.voxelcounts[1];
	td.model_dimensions[2] = model_parameters.voxelcounts[2];
	D3D11_SUBRESOURCE_DATA transformbufferinit;
	transformbufferinit.pSysMem = &td;
	h = device->CreateBuffer(&constantBufferDesc_transformbuffer, &transformbufferinit, &m_modeltexturetransformbuffer);
	if (h != S_OK)
	{
		TRM_utils::debug("Model texture transform buffer creation error.");
	}

	//Create the dynamic model-world transform buffer
	if (m_modelworldtransformbuffer != nullptr)
	{
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}
	const CD3D11_BUFFER_DESC constantBufferDesc_position(sizeof(dtransforms_for_shaders), D3D11_BIND_CONSTANT_BUFFER);
	h = device->CreateBuffer(&constantBufferDesc_position, nullptr, &m_modelworldtransformbuffer);
	if (h != S_OK)
	{
		TRM_utils::debug("Model world transform buffer creation error.");
	}

	//Initialize transitioner to whatever it's previous final state was
	transitioner.Initialize(transitioner.FinalState());
	UpdateModelTransform(transitioner.FinalState());
}

bool SpatialModel::UpdateSpatialBuffer(ID3D11DeviceContext * deviceContext)
{
	//Load the current position_transform into the buffer
	//TRM_utils::debug("Updating spatial buffer.");
	if (update_transform_buffer)
	{
		//TRM_utils::debug("Updating transform buffer.");
		deviceContext->UpdateSubresource(m_modelworldtransformbuffer, 0, nullptr, &dtransforms_for_shaders, 0, 0);
		update_transform_buffer = false;
	}

	return true;
}


void SpatialModel::UpdateIntersectionTest(XMFLOAT3 headposition, XMFLOAT3 gazedirection)
{
	//XMVECTOR describing the plane coefficients (A, B, C, D) for the plane equation Ax+By+Cz+D=0

	//normalize gazedirection
	XMVECTOR gazedir_v = XMLoadFloat3(&gazedirection);
	gazedir_v = XMVector4Normalize(gazedir_v);
	XMStoreFloat3(&gazedirection, gazedir_v);

	XMFLOAT4 worldspace_points[2];
	worldspace_points[0] = XMFLOAT4(
		headposition.x,
		headposition.y,
		headposition.z,
		1.0f);
	worldspace_points[1] = XMFLOAT4(
		headposition.x + gazedirection.x,
		headposition.y + gazedirection.y,
		headposition.z + gazedirection.z,
		1.0f);

	XMFLOAT3 cursor;
	cursor.x = worldspace_points[1].x;
	cursor.y = worldspace_points[1].y;
	cursor.z = worldspace_points[1].z;

	//debug_renderer.AddCursor(cursor, 0.05, XMFLOAT4(1, 0, 0, 1));

	XMVECTOR mspace_points[2];

	for (int n = 0; n < 2; n++)
	{
		mspace_points[n] = XMLoadFloat4(&worldspace_points[n]);
		mspace_points[n] = XMVector4Transform(mspace_points[n], dtransforms_for_DXfunctions.worldToModel);
		//tspace_points[n] = XMVector4Transform(tspace_points[n], Modelspace_to_Texturespace_Transform);
	}

	intersected = false;
	intersectiondistance = FLT_MAX;

	for (int n = 0; n < 6; n++)
	{
		XMFLOAT3 l1, l2;
		XMFLOAT3 p1, p2, p3;

		XMStoreFloat3(&l1, mspace_points[0]);
		XMStoreFloat3(&l2, mspace_points[1]);

		RayPlaneIntersectionSolution solution = RayPlaneIntersection(l1, l2,
			modelspace_parameters.get_plane_point(n, 0),
			modelspace_parameters.get_plane_point(n, 1),
			modelspace_parameters.get_plane_point(n, 2));

		if (
			solution.rayplanespace_intersection.x > 0 &&
			solution.rayplanespace_intersection.y >= 0 &&
			solution.rayplanespace_intersection.y <= 1 &&
			solution.rayplanespace_intersection.z >= 0 &&
			solution.rayplanespace_intersection.z <= 1)
		{
			XMFLOAT3 result;
			result = DXMathHelper::xmfloat3_component_subtract(l2, l1);
			result = DXMathHelper::xmfloat3_component_multiply(result, solution.rayplanespace_intersection.x);
			result = DXMathHelper::xmfloat3_component_add(l1, result);
			XMVECTOR result_wspace = XMLoadFloat3(&result);
			result_wspace.m128_f32[3] = 1;
			result_wspace = XMVector4Transform(result_wspace, dtransforms_for_DXfunctions.modelToWorld);
			XMFLOAT3 result_wspace_xmf3;
			XMStoreFloat3(&result_wspace_xmf3, result_wspace);
			debug_renderer.AddCursor(result_wspace_xmf3, 0.05, XMFLOAT4(1, 1, 1, 1));

			for (int n = 0; n < 8; n++)
			{
				XMFLOAT3 corner_wspace_xmf3;
				XMVECTOR corner_wspace = XMVector4Transform(modelspace_parameters.corners[n], dtransforms_for_DXfunctions.modelToWorld);
				XMStoreFloat3(&corner_wspace_xmf3, corner_wspace);
				debug_renderer.AddCursor(corner_wspace_xmf3, 0.05, XMFLOAT4(0, 0, 1, 1));
			}

			intersected = true;
			if (solution.rayplanespace_intersection.x < intersectiondistance)
			{
				intersectiondistance = solution.rayplanespace_intersection.x;
			}

		}
	}
}

XMFLOAT3 SpatialModel::Modelspace_to_Texturespace(XMFLOAT3 realspace_vector)
{
	return DXMathHelper::Transform(realspace_vector, &stransforms_for_DXfunctions.modelToTexturespace);
}

XMFLOAT3 SpatialModel::Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector)
{
	return DXMathHelper::Transform(texturespace_vector, &stransforms_for_DXfunctions.textureToModelspace);
}

XMFLOAT3 SpatialModel::Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector)
{
	//TRM_utils::debug("Transform parameters for Voxelspace_To_Texturespace is defined but not checked.");

	//return DXMathHelper::Transform(voxelspace_vector, &Voxelspace_to_Texturespace_Transform);

	XMFLOAT3 retval;
	//Must add 0.5 to each component to point to the center of the voxel, since
	//this is actually where the corner of the marching cube is
	retval.x = (voxelspace_vector.x + 0.5) / this->model_parameters.voxelcounts[0];
	retval.y = (voxelspace_vector.y + 0.5) / this->model_parameters.voxelcounts[1];
	retval.z = (voxelspace_vector.z + 0.5) / this->model_parameters.voxelcounts[2];
	return retval;
}

XMFLOAT3 SpatialModel::Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector)
{
	TRM_utils::debug("Transform parameters for Voxelspace_to_Modelspace is defined but not checked.");
	XMFLOAT3 texturespace_vector = Voxelspace_to_Texturespace(voxelspace_vector);
	return Texturespace_to_Modelspace(texturespace_vector);
}

XMFLOAT3 SpatialModel::Modelspace_Center()
{
	XMFLOAT3 retval;
	XMStoreFloat3(&retval, modelspace_parameters.center);
	return retval;
}

bool SpatialModel::Texturespace_Modelspace_Handedness_IsOpposite()
{
	return texturespace_parameters.right_handed != modelspace_parameters.right_handed;
}

XMFLOAT3 SpatialModel::GetNextPosition()
{
	return transitioner.FinalState().transform.position;
}

void SpatialModel::SetPosition(DirectX::XMFLOAT3 position, long long time)
{
	SpatialModel::SetPosition(position, time, 10000000); //unit of time is 100 ns, so thiis is a 1 s transition
}

void SpatialModel::SetPosition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime)
{
	TRM_utils::debug("Setting position.");
	Transform_Transition::TransformState current_state = transitioner.CurrentTransform(currenttime);
	current_state.transform.position = new_position;
	transitioner.StartTransform(currenttime, transitiontime, current_state.transform);
	UpdateModelTransform(currenttime);
}

void SpatialModel::SetTransform(Transform_Transition::TransformParameters new_transform, long long  currenttime, long long  transitiontime)
{
	TRM_utils::debug("Set transform called.");
	transitioner.StartTransform(currenttime, transitiontime, new_transform);
	UpdateModelTransform(currenttime);
}

Transform_Transition::TransformState SpatialModel::GetCurrentTransform(long long currenttime)
{
	return transitioner.CurrentTransform(currenttime);
}

void SpatialModel::UpdateModelTransform(Transform_Transition::TransformState state)
{
	//TRM_utils::debug("Updating transform.");

	if (!Transform_Transition::ParametersValid(state.transform))
	{
		TRM_utils::debug("Invalid transform.");
		return;
	}

	//TRM_utils::debug("Orientation Forward: " + DXMathHelper::xmfloat3_tostring(current_state.transform.orientation.forward));
	//TRM_utils::debug("Orientation Up: " + DXMathHelper::xmfloat3_tostring(current_state.transform.orientation.up));
	//TRM_utils::debug("Camera Forward: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.forward));
	//TRM_utils::debug("Camera Up: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.up));

	XMFLOAT3 inverse_center = DXMathHelper::xmfloat3_component_multiply(Modelspace_Center(), -1.0f);

	const XMMATRIX translation_to_modelcenter = XMMatrixTranslationFromVector(XMLoadFloat3(&(inverse_center)));
	const XMMATRIX worldTranslation = XMMatrixTranslationFromVector(XMLoadFloat3(&(state.transform.position)));


	//TRM_utils::debug("World translation is " + TRM_utils::tostring(current_state.transform.position.x) + ", " +	TRM_utils::tostring(current_state.transform.position.y) + ", " + TRM_utils::tostring(current_state.transform.position.z));

	XMMATRIX modelRotation;
	XMMATRIX cameraDeRotation;

	XMFLOAT3 zero = XMFLOAT3(0, 0, 0);
	XMVECTOR eye = XMLoadFloat3(&zero);

	XMFLOAT3 testvec;
	float result;
	DXMathHelper::xmfloat3_cross(state.transform.orientation.forward, state.transform.orientation.up, &testvec);
	result = DXMathHelper::xmfloat3_length(testvec);
	//TRM_utils::debug(TRM_utils::tostring(result));
	if (result != 0.0f) //Protect against zeros
	{
		XMVECTOR focus = XMLoadFloat3(&state.transform.orientation.forward);
		XMVECTOR up = XMLoadFloat3(&state.transform.orientation.up);

		modelRotation = XMMatrixLookAtRH(eye, focus, up);
		//TRM_utils::debug("Successful orientation lookat.");
	}
	else
	{
		TRM_utils::debug("Failed orientation lookat.");
		modelRotation = XMMatrixIdentity();
	}

	DXMathHelper::xmfloat3_cross(state.transform.head.forward, state.transform.head.up, &testvec);
	result = DXMathHelper::xmfloat3_length(testvec);
	//TRM_utils::debug(TRM_utils::tostring(result));
	if (result != 0.0f) //Protect against zeros
	{
		XMVECTOR focus = XMLoadFloat3(&state.transform.head.forward);
		XMVECTOR up = XMLoadFloat3(&state.transform.head.up);
		cameraDeRotation = XMMatrixLookAtRH(eye, focus, up);
		//TRM_utils::debug("Successful camera lookat.");
		cameraDeRotation = XMMatrixInverse(nullptr, cameraDeRotation);
		//TRM_utils::debug("Successful inversion.");
	}
	else
	{
		TRM_utils::debug("Failed camera de-lookat.");
		cameraDeRotation = XMMatrixIdentity();
	}

	XMMATRIX modelTransform;
	modelTransform = XMMatrixMultiply(translation_to_modelcenter, modelRotation);
	modelTransform = XMMatrixMultiply(modelTransform, cameraDeRotation);
	modelTransform = XMMatrixMultiply(modelTransform, worldTranslation); //Now translate within space after rotation around the center


	dtransforms_for_DXfunctions.modelToWorld = modelTransform;
	dtransforms_for_shaders.modelToWorld = XMMatrixTranspose(dtransforms_for_DXfunctions.modelToWorld);
	dtransforms_for_DXfunctions.worldToModel = XMMatrixInverse(nullptr, modelTransform);
	dtransforms_for_shaders.worldToModel = XMMatrixTranspose(dtransforms_for_DXfunctions.worldToModel);

	XMMATRIX normalTransform;
	normalTransform = XMMatrixMultiply(modelRotation, cameraDeRotation);
	dtransforms_for_DXfunctions.modelToWorld_normal = normalTransform;
	dtransforms_for_shaders.modelToWorld_normal = XMMatrixTranspose(dtransforms_for_DXfunctions.modelToWorld_normal);
	dtransforms_for_DXfunctions.worldToModel_normal = XMMatrixInverse(nullptr, normalTransform);
	dtransforms_for_shaders.worldToModel_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, dtransforms_for_DXfunctions.worldToModel_normal));

	update_transform_buffer = true;
}

SpatialModel::RayPlaneIntersectionSolution SpatialModel::RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, XMFLOAT3 p1, XMFLOAT3 p2, XMFLOAT3 p3)
{

	//ray_plane_solution is not in a cartesian space; rayplane_solution.rayplanespace_position[0] is the lerp quantity starting at S_tex with a spatial derivative of K_tex
	//in other words, the position is S_tex + position[0]*K_tex

	RayPlaneIntersectionSolution retval;

	XMMATRIX A;
	XMVECTOR B;

	//A.r[0]={ l2.x-l1.x, p2.x - p1.x, p3.x - p1.x, 0 };
	//A.r[1] = { l2.y - l1.y, p2.y - p1.y, p3.y - p1.y, 0 };
	//A.r[2] = { l2.z - l1.z, p2.z - p1.z, p3.z - p1.z, 0 };
	A.r[0] = { l1.x - l2.x,l1.y - l2.y,l1.z - l2.z,0 };
	A.r[1] = { p2.x - p1.x,p2.y - p1.y,p2.z - p1.z,0 };
	A.r[2] = { p3.x - p1.x, p3.y - p1.y, p3.z - p1.z,0 };
	A.r[3] = { 0,0,0,1 };

	B = { l1.x - p1.x, l1.y - p1.y, l1.z - p1.z };

	XMVECTOR vdet;

	XMMATRIX invA = XMMatrixInverse(&vdet, A);

	float det = vdet.m128_f32[0];

	if (det != 0)
	{
		retval.exists = true;
		XMVECTOR rayplanespace_position = XMVector3Transform(B, invA);
		XMStoreFloat3(&retval.rayplanespace_intersection, rayplanespace_position);
	}
	else
	{
		retval.exists = false;
		retval.rayplanespace_intersection = XMFLOAT3(NAN, NAN, NAN);
	}
	return retval;
}

void SpatialModel::UpdateModelTransform(long long  currenttime)
{
	if (transitioner.TransitionFinished())
	{
		return;
	}

	UpdateModelTransform(transitioner.CurrentTransform(currenttime));
}

