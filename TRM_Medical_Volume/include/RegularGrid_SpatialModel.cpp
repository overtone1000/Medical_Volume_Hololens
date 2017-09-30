#include "pch.h"
#include "RegularGrid_SpatialModel.h"

SpatialModel_Primitives::SpatialModel_Primitives()
{
	InitializeToTexturespace();
	ConvertCornersToPlanes();
}

SpatialModel_Primitives::SpatialModel_Primitives(XMMATRIX* Texturespace_To_Desiredspace)
{
	InitializeToTexturespace();
	
	center = XMVector4Transform(center, *Texturespace_To_Desiredspace);
	XMStoreFloat3(&center_xmf3, center);
	for (int n = 0; n < 8; n++)
	{
		corners[n] = XMVector4Transform(corners[n],*Texturespace_To_Desiredspace);
		XMStoreFloat4(&corners_xmf[n], corners[n]);
	}
	ConvertCornersToPlanes();
}

SpatialModel_Primitives::~SpatialModel_Primitives()
{
}

void SpatialModel_Primitives::InitializeToTexturespace()
{
	XMFLOAT4 cent = XMFLOAT4(0.5, 0.5, 0.5, 1);
	center=XMLoadFloat4(&cent);
	XMStoreFloat3(&center_xmf3, center);

	corners_xmf[0] = XMFLOAT4(0, 0, 0, 1);
	corners_xmf[1] = XMFLOAT4(1, 0, 0, 1);
	corners_xmf[2] = XMFLOAT4(0, 1, 0, 1);
	corners_xmf[3] = XMFLOAT4(1, 1, 0, 1);
	corners_xmf[4] = XMFLOAT4(0, 0, 1, 1);
	corners_xmf[5] = XMFLOAT4(1, 0, 1, 1);
	corners_xmf[6] = XMFLOAT4(0, 1, 1, 1);
	corners_xmf[7] = XMFLOAT4(1, 1, 1, 1);
	
	for (int n = 0; n < 8; n++)
	{
		corners[n] = XMLoadFloat4(&(corners_xmf[n]));
	}
}

void SpatialModel_Primitives::ConvertCornersToPlanes()
{
	//Front
	planes[0] = XMPlaneFromPoints(
		corners[0],
		corners[1],
		corners[2]
	);
	//Back
	planes[1] = XMPlaneFromPoints(
		corners[4],
		corners[5],
		corners[6]
	);
	//Top
	planes[2] = XMPlaneFromPoints(
		corners[0],
		corners[1],
		corners[4]
	);
	//Bottom
	planes[3] = XMPlaneFromPoints(
		corners[2],
		corners[3],
		corners[6]
	);
	//Left
	planes[4] = XMPlaneFromPoints(
		corners[0],
		corners[4],
		corners[2]
	);
	//Right
	planes[5] = XMPlaneFromPoints(
		corners[1],
		corners[5],
		corners[3]
	);
}

SpatialModel_Primitives RegularGrid_SpatialModel::texturespace_primitives; //must define the static member

RegularGrid_SpatialModel::RegularGrid_SpatialModel()
{
}

RegularGrid_SpatialModel::~RegularGrid_SpatialModel()
{
	ReleaseResources();
}

void RegularGrid_SpatialModel::EnableRendering()
{
	rendering_enabled = true;
}

void RegularGrid_SpatialModel::DisableRendering()
{
	rendering_enabled = false;
}

bool RegularGrid_SpatialModel::UpdateSpatialBuffer(ID3D11DeviceContext * deviceContext)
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

void RegularGrid_SpatialModel::ReleaseResources()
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

void RegularGrid_SpatialModel::InitializeSpatialModel(ID3D11Device * device, RegularGridSpatialParameters spatial_parameters)
{
	//Store spatial_parameters and create transform matrices
	this->spatial_parameters = spatial_parameters;
	ConfigureTransforms(); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

	//Create the model-world transform buffer
	if (m_modelworldtransformbuffer != nullptr)
	{
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}
	const CD3D11_BUFFER_DESC constantBufferDesc_position(sizeof(dtransforms_for_shaders), D3D11_BIND_CONSTANT_BUFFER);
	HRESULT h1 = device->CreateBuffer(&constantBufferDesc_position, nullptr, &m_modelworldtransformbuffer);

	if (h1 != S_OK)
	{
		TRM_utils::debug("Model world transform buffer creation error.");
	}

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
	td.model_dimensions[0] = spatial_parameters.model_voxelcounts[0];
	td.model_dimensions[1] = spatial_parameters.model_voxelcounts[1];
	td.model_dimensions[2] = spatial_parameters.model_voxelcounts[2];
	D3D11_SUBRESOURCE_DATA transformbufferinit;
	transformbufferinit.pSysMem = &td;
	
	HRESULT h2 = device->CreateBuffer(&constantBufferDesc_transformbuffer, &transformbufferinit, &m_modeltexturetransformbuffer);
	if (h2 != S_OK)
	{
		TRM_utils::debug("Model texture transform buffer creation error.");
	}

	//Initialize transitioner to whatever it's previous final state was
	transitioner.Initialize(transitioner.FinalState());
	UpdateModelTransform(transitioner.FinalState());
}

bool RegularGrid_SpatialModel::Intersected()
{
	return intersected;
}
void RegularGrid_SpatialModel::UpdateIntersectionTest(XMFLOAT3 headposition, XMFLOAT3 gazedirection)
{
	//XMVECTOR describing the plane coefficients (A, B, C, D) for the plane equation Ax+By+Cz+D=0

	//Transform the gaze origin and direction to texture space
	XMFLOAT4 worldspace_points[2];
	worldspace_points[0] = XMFLOAT4(
		headposition.x, 
		headposition.y,
		headposition.z,
		1.0f);
	worldspace_points[1] = XMFLOAT4(
		headposition.x+gazedirection.x, 
		headposition.y+gazedirection.y, 
		headposition.z+gazedirection.z, 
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

	XMFLOAT3 l1, l2;
	XMFLOAT3 p1, p2, p3;

	XMStoreFloat3(&l1, mspace_points[0]);
	XMStoreFloat3(&l2, mspace_points[1]);
	XMStoreFloat3(&p1, modelspace_primitives.corners[0]);
	XMStoreFloat3(&p2, modelspace_primitives.corners[1]);
	XMStoreFloat3(&p3, modelspace_primitives.corners[2]);

	XMFLOAT3 intersection_rayplanespace = RayPlaneIntersection(l1, l2, p1, p2, p3);
	intersected = false;

	if (
		intersection_rayplanespace.x > 0 &&
		intersection_rayplanespace.y >= 0 &&
		intersection_rayplanespace.y <= 1 &&
		intersection_rayplanespace.z >= 0 &&
		intersection_rayplanespace.z <= 1)
	{
		XMFLOAT3 result;
		result = DXMathHelper::xmfloat3_component_subtract(l2, l1);
		result = DXMathHelper::xmfloat3_component_multiply(result, intersection_rayplanespace.x);
		result = DXMathHelper::xmfloat3_component_add(l1, result);
		XMVECTOR result_wspace = XMLoadFloat3(&result);
		result_wspace.m128_f32[3] = 1;
		result_wspace = XMVector4Transform(result_wspace, dtransforms_for_DXfunctions.modelToWorld);
		XMFLOAT3 result_wspace_xmf3;
		XMStoreFloat3(&result_wspace_xmf3, result_wspace);
		debug_renderer.AddCursor(result_wspace_xmf3, 0.05, XMFLOAT4(1, 1, 1, 1));
		intersected = true;
	}

	for (int n = 0; n < 8; n++)
	{
		XMFLOAT3 corner_wspace_xmf3;
		XMVECTOR corner_wspace = XMVector4Transform(modelspace_primitives.corners[n], dtransforms_for_DXfunctions.modelToWorld);
		XMStoreFloat3(&corner_wspace_xmf3, corner_wspace);
		debug_renderer.AddCursor(corner_wspace_xmf3, 0.05, XMFLOAT4(0, 0, 1, 1));
	}

	return;

	for (int n = 0; n < 6; n++)
	{
		XMVECTOR result = XMPlaneIntersectLine(modelspace_primitives.planes[n], mspace_points[0], mspace_points[1]);
		XMFLOAT3 result_f3;
		XMStoreFloat3(&result_f3, result);

		XMVECTOR result_world = XMVector4Transform(result, dtransforms_for_DXfunctions.modelToWorld);
		XMFLOAT3 result_world_f3;
		XMStoreFloat3(&result_world_f3, result_world);
		debug_renderer.AddCursor(result_world_f3, 0.1, XMFLOAT4(0, 1, 0, 1));
		std::vector<XMFLOAT3> curve;
		curve.push_back(cursor);
		curve.push_back(result_world_f3);
		debug_renderer.AddCurve(curve, XMFLOAT4(0, 0, 1, 1));

		if (result_f3.x >= 0 &&
			result_f3.x <= 1 &&
			result_f3.y >= 0 &&
			result_f3.y <= 1 &&
			result_f3.z >= 0 &&
			result_f3.z <= 1)
		{
			intersected = true;
			return;
		}
	}

	intersected = false;
	return;
}

XMFLOAT3 RegularGrid_SpatialModel::Modelspace_to_Texturespace(XMFLOAT3 realspace_vector)
{
	return DXMathHelper::Transform(realspace_vector, &stransforms_for_DXfunctions.modelToTexturespace);
}

XMFLOAT3 RegularGrid_SpatialModel::Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector)
{
	return DXMathHelper::Transform(texturespace_vector, &stransforms_for_DXfunctions.textureToModelspace);
}

XMFLOAT3 RegularGrid_SpatialModel::Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector)
{
	//TRM_utils::debug("Transform parameters for Voxelspace_To_Texturespace is defined but not checked.");

	//return DXMathHelper::Transform(voxelspace_vector, &Voxelspace_to_Texturespace_Transform);

	XMFLOAT3 retval;
	//Must add 0.5 to each component to point to the center of the voxel, since
	//this is actually where the corner of the marching cube is
	retval.x = (voxelspace_vector.x + 0.5) / this->spatial_parameters.model_voxelcounts[0];
	retval.y = (voxelspace_vector.y + 0.5) / this->spatial_parameters.model_voxelcounts[1];
	retval.z = (voxelspace_vector.z + 0.5) / this->spatial_parameters.model_voxelcounts[2];
	return retval;
}

XMFLOAT3 RegularGrid_SpatialModel::Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector)
{
	TRM_utils::debug("Transform parameters for Voxelspace_to_Modelspace is defined but not checked.");
	return DXMathHelper::Transform(voxelspace_vector, &Voxelspace_to_Modelspace_Transform);
}

XMFLOAT3 RegularGrid_SpatialModel::Modelspace_Center()
{
	return modelspace_primitives.center_xmf3;
}

bool RegularGrid_SpatialModel::Texturespace_Modelspace_Handedness_IsOpposite()
{
	return spatial_parameters.modelspace_is_righthanded != spatial_parameters.texturespace_is_righthanded;
}

ID3D11Buffer ** RegularGrid_SpatialModel::ModelTextureTransformBuffer()
{
	return &m_modeltexturetransformbuffer;
}

ID3D11Buffer ** RegularGrid_SpatialModel::ModelWorldTransformBuffer()
{
	return &m_modelworldtransformbuffer;
}

void RegularGrid_SpatialModel::ConfigureTransforms()
{
	TRM_utils::debug("Defining texturespace to modelspace");
	Define_Texturespace_to_Modelspace_Transform();
	TRM_utils::debug("Defining modelspace to texturespace");
	Define_Modelspace_to_Texturespace_Transform(); //has to be defined after Texturespace_to_Modelspace (dependent)
	TRM_utils::debug("Defining voxelspace to texturespace");
	Define_Voxelspace_to_Texturespace_Transform();
	TRM_utils::debug("Defining voxelspace to modelspace");
	Define_Voxelspace_to_Modelspace_Transform(); //has to be defined after Voxelspace_to_Texturespace (dependent)
	TRM_utils::debug("Defining modelspace center");

	modelspace_primitives = SpatialModel_Primitives(&stransforms_for_DXfunctions.textureToModelspace);
}

void RegularGrid_SpatialModel::Define_Modelspace_to_Texturespace_Transform()
{
	stransforms_for_DXfunctions.modelToTexturespace = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace);
	stransforms_for_DXfunctions.modelToTexturespace_normal = XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace_normal);
}

void RegularGrid_SpatialModel::Define_Texturespace_to_Modelspace_Transform()
{
	XMFLOAT3 from_to_to_normals[3];
	from_to_to_normals[0] = DXMathHelper::xmfloat3_norm(spatial_parameters.model_directions[0]);
	from_to_to_normals[1] = DXMathHelper::xmfloat3_norm(spatial_parameters.model_directions[1]);
	from_to_to_normals[2] = DXMathHelper::xmfloat3_norm(spatial_parameters.model_directions[2]);
	if (Texturespace_Modelspace_Handedness_IsOpposite())
	{
		from_to_to_normals[2].x = -from_to_to_normals[2].x;
		from_to_to_normals[2].y = -from_to_to_normals[2].y;
		from_to_to_normals[2].z = -from_to_to_normals[2].z;
	}

	XMFLOAT3 realspace_orig = DXMathHelper::xmfloat3_component_multiply(modelspace_origin(), spatial_parameters.scale_ratio);
	XMFLOAT3 realspace_dim = DXMathHelper::xmfloat3_component_multiply(modelspace_dimensions(), spatial_parameters.scale_ratio);

	stransforms_for_DXfunctions.textureToModelspace = CreateTransform(
		texturespace_origin(), realspace_orig, texturespace_dimensions(), realspace_dim,
		from_to_to_normals);

	stransforms_for_DXfunctions.textureToModelspace_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, stransforms_for_DXfunctions.textureToModelspace));
}

void RegularGrid_SpatialModel::Define_Voxelspace_to_Texturespace_Transform()
{
	//Transforms from the top left corner of the voxel (based on index) to texture space

	XMFLOAT3 from_to_to_normals[3];
	from_to_to_normals[0] = XMFLOAT3(1, 0, 0);
	from_to_to_normals[1] = XMFLOAT3(0, 1, 0);
	from_to_to_normals[2] = XMFLOAT3(0, 0, 1);

	XMFLOAT3 voxelspace_orig = XMFLOAT3(0, 0, 0);
	XMFLOAT3 texturespace_orig = XMFLOAT3(0, 0, 0);

	XMFLOAT3 voxelspace_dimensions = XMFLOAT3(this->spatial_parameters.model_voxelcounts[0] + 1, this->spatial_parameters.model_voxelcounts[1] + 1, this->spatial_parameters.model_voxelcounts[2] + 1); //To map all the way to 1 in texturespace, just count one more voxel in each direction
	XMFLOAT3 texturespace_dimensions = XMFLOAT3(1, 1, 1);

	Voxelspace_to_Texturespace_Transform = CreateTransform(
		voxelspace_orig, texturespace_orig, voxelspace_dimensions, texturespace_dimensions,
		from_to_to_normals);
}

void RegularGrid_SpatialModel::Define_Voxelspace_to_Modelspace_Transform()
{
	//This throws an exception. Not sure why.
	//Voxelspace_to_Modelspace_Transform = DirectX::XMMatrixMultiply(Voxelspace_to_Texturespace_Transform, Texturespace_to_Modelspace_Transform); //no idea why this was throwing exceptions
}

DirectX::XMMATRIX RegularGrid_SpatialModel::CreateTransform(XMFLOAT3 from_origin,
	XMFLOAT3 to_origin, XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions, XMFLOAT3 from_to_to_normals[3])
{
	DirectX::XMFLOAT4X4 retval;

	float from_orig_f[3];
	DXMathHelper::xmfloat3_to_float3(from_origin, from_orig_f);
	float from_dim_f[3];
	DXMathHelper::xmfloat3_to_float3(from_dimensions, from_dim_f);
	float to_orig_f[3];
	DXMathHelper::xmfloat3_to_float3(to_origin, to_orig_f);
	float to_dim_f[3];
	DXMathHelper::xmfloat3_to_float3(to_dimensions, to_dim_f);
	float from_to_to_norm_f[3][3];
	for (int n = 0; n <= 2; n++)
	{
		DXMathHelper::xmfloat3_to_float3(from_to_to_normals[n], from_to_to_norm_f[n]);
	}

	for (int col = 0; col <= 3; col++)
	{
		for (int row = 0; row <= 3; row++)
		{
			retval.m[row][col] = 0.0;
		}
	}

	//This part was derived. It's only been tested with texture to realspace,
	//which is limited because the from_origin and from_dimensions are so straightforward
	//realspace from_origin is also defined as zero
	//while this appears to serve for now, it could benefit from more thorough proof
	for (int row = 0; row <= 2; row++)
	{
		retval.m[row][3] = to_orig_f[row];
		for (int col = 0; col <= 2; col++)
		{
			retval.m[row][col] = to_dim_f[row] * from_to_to_norm_f[row][col] / (from_dim_f[col] - from_orig_f[col]);
			retval.m[row][3] += (-from_orig_f[col] * retval.m[row][col]); //subtracts contribution of displacement of the from_space origin
		}
	}
	retval.m[3][3] = 1.0; //This is necessary to allow inversion of the matrix.

	XMMATRIX m_retval = XMLoadFloat4x4(&retval);
	TRM_utils::debug("Transform created.");
	return m_retval;
}

XMFLOAT3 RegularGrid_SpatialModel::modelspace_origin()
{
	return spatial_parameters.model_origin;
}

XMFLOAT3 RegularGrid_SpatialModel::modelspace_dimensions()
{
	XMFLOAT3 retval;
	retval.x = spatial_parameters.model_voxelcounts[0] * spatial_parameters.model_voxeldimensions.x;
	retval.y = spatial_parameters.model_voxelcounts[1] * spatial_parameters.model_voxeldimensions.y;
	retval.z = spatial_parameters.model_voxelcounts[2] * spatial_parameters.model_voxeldimensions.z;
	return retval;
}

XMFLOAT3 RegularGrid_SpatialModel::texturespace_origin()
{
	return XMFLOAT3(0.0, 0.0, 0.0);
}

XMFLOAT3 RegularGrid_SpatialModel::texturespace_dimensions()
{
	return XMFLOAT3(1.0, 1.0, 1.0);
}

XMFLOAT3 RegularGrid_SpatialModel::GetNextPosition()
{
	return transitioner.FinalState().transform.position;
}

void RegularGrid_SpatialModel::SetPosition(DirectX::XMFLOAT3 position, long long time)
{
	RegularGrid_SpatialModel::SetPosition(position, time, 10000000); //unit of time is 100 ns, so thiis is a 1 s transition
}

void RegularGrid_SpatialModel::SetPosition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime)
{
	TRM_utils::debug("Setting position.");
	Transform_Transition::TransformState current_state = transitioner.CurrentTransform(currenttime);
	current_state.transform.position = new_position;
	transitioner.StartTransform(currenttime, transitiontime, current_state.transform);
	UpdateModelTransform(currenttime);
}

void RegularGrid_SpatialModel::SetTransform(Transform_Transition::TransformParameters new_transform, long long  currenttime, long long  transitiontime)
{
	TRM_utils::debug("Set transform called.");
	transitioner.StartTransform(currenttime, transitiontime, new_transform);
	UpdateModelTransform(currenttime);
}

Transform_Transition::TransformState RegularGrid_SpatialModel::GetCurrentTransform(long long currenttime)
{
	return transitioner.CurrentTransform(currenttime);
}

void RegularGrid_SpatialModel::UpdateModelTransform(Transform_Transition::TransformState state)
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

	XMFLOAT3 inverse_center = DXMathHelper::xmfloat3_component_multiply(modelspace_primitives.center_xmf3, -1.0f);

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

	DXMathHelper::xmfloat3_cross(state.transform.camera.forward, state.transform.camera.up, &testvec);
	result = DXMathHelper::xmfloat3_length(testvec);
	//TRM_utils::debug(TRM_utils::tostring(result));
	if (result != 0.0f) //Protect against zeros
	{
		XMVECTOR focus = XMLoadFloat3(&state.transform.camera.forward);
		XMVECTOR up = XMLoadFloat3(&state.transform.camera.up);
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

XMFLOAT3 RegularGrid_SpatialModel::RayPlaneIntersection(XMFLOAT3 l1, XMFLOAT3 l2, XMFLOAT3 p1, XMFLOAT3 p2, XMFLOAT3 p3)
{
	
		//ray_plane_solution is not in a cartesian space; rayplane_solution.rayplanespace_position[0] is the lerp quantity starting at S_tex with a spatial derivative of K_tex
		//in other words, the position is S_tex + position[0]*K_tex
		
	XMMATRIX A;
	XMVECTOR B;

	//A.r[0]={ l2.x-l1.x, p2.x - p1.x, p3.x - p1.x, 0 };
	//A.r[1] = { l2.y - l1.y, p2.y - p1.y, p3.y - p1.y, 0 };
	//A.r[2] = { l2.z - l1.z, p2.z - p1.z, p3.z - p1.z, 0 };
	A.r[0] = { l1.x-l2.x,l1.y-l2.y,l1.z-l2.z,0 };
	A.r[1] = { p2.x - p1.x,p2.y - p1.y,p2.z - p1.z,0 };
	A.r[2] = { p3.x - p1.x, p3.y - p1.y, p3.z - p1.z,0 };
	A.r[3] = { 0,0,0,1 };

	B = { l1.x - p1.x, l1.y - p1.y, l1.z - p1.z };

	XMVECTOR vdet;

	XMMATRIX invA = XMMatrixInverse(&vdet, A);

	float det = vdet.m128_f32[0];

	if (det != 0)
	{
		XMVECTOR rayplanespace_position = XMVector3Transform(B, invA);
		XMFLOAT3 result;
		XMStoreFloat3(&result, rayplanespace_position);
		return result;
	}
	else
	{
		return XMFLOAT3(NAN, NAN, NAN);
	}
}

void RegularGrid_SpatialModel::UpdateModelTransform(long long  currenttime)
{
	if (transitioner.TransitionFinished())
	{
		return;
	}
	
	UpdateModelTransform(transitioner.CurrentTransform(currenttime));
}