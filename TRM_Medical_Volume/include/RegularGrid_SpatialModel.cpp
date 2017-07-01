#include "pch.h"
#include "RegularGrid_SpatialModel.h"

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
		deviceContext->UpdateSubresource(m_modelworldtransformbuffer, 0, nullptr, &dtransforms, 0, 0);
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

	//Initialize transitioner
	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.position = XMFLOAT3(0, 0, 2);
	initialstate.transform.orientation.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.orientation.up = XMFLOAT3(0, 1, 0);
	initialstate.transform.camera.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.camera.up = XMFLOAT3(0, 1, 0);
	transitioner.Initialize(initialstate);

	//Create the model-world transform buffer
	if (m_modelworldtransformbuffer != nullptr)
	{
		m_modelworldtransformbuffer->Release();
		m_modelworldtransformbuffer = nullptr;
	}
	const CD3D11_BUFFER_DESC constantBufferDesc_position(sizeof(dtransforms), D3D11_BIND_CONSTANT_BUFFER);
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
	constantBufferDesc_transformbuffer.ByteWidth = sizeof(TransformData);
	constantBufferDesc_transformbuffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constantBufferDesc_transformbuffer.Usage = D3D11_USAGE_IMMUTABLE;
	constantBufferDesc_transformbuffer.CPUAccessFlags = 0;// D3D11_CPU_ACCESS_FLAG::D3D11_CPU_ACCESS_WRITE;
	constantBufferDesc_transformbuffer.MiscFlags = 0;
	TransformData td;
	td.textureToModelspace = XMMatrixTranspose(Texturespace_to_Modelspace_Transform);
	td.textureToModelspace_normal = XMMatrixTranspose(Texturespace_to_Modelspace_Transform_Normal);
	td.modelToTexturespace = XMMatrixTranspose(Modelspace_to_Texturespace_Transform);
	td.modelToTexturespace_normal = XMMatrixTranspose(Modelspace_to_Texturespace_Transform_Normal);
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


}

XMFLOAT3 RegularGrid_SpatialModel::Modelspace_to_Texturespace(XMFLOAT3 realspace_vector)
{
	return DXMathHelper::Transform(realspace_vector, &Modelspace_to_Texturespace_Transform);
}

XMFLOAT3 RegularGrid_SpatialModel::Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector)
{
	return DXMathHelper::Transform(texturespace_vector, &Texturespace_to_Modelspace_Transform);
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
	return modelspace_model_center;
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
	modelspace_model_center = Texturespace_to_Modelspace(XMFLOAT3(0.5, 0.5, 0.5));	
}

void RegularGrid_SpatialModel::Define_Modelspace_to_Texturespace_Transform()
{
	Modelspace_to_Texturespace_Transform = XMMatrixInverse(nullptr, Texturespace_to_Modelspace_Transform);
	Modelspace_to_Texturespace_Transform_Normal = XMMatrixInverse(nullptr, Texturespace_to_Modelspace_Transform_Normal);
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

	Texturespace_to_Modelspace_Transform = CreateTransform(
		texturespace_origin(), realspace_orig, texturespace_dimensions(), realspace_dim,
		from_to_to_normals);

	Texturespace_to_Modelspace_Transform_Normal = XMMatrixTranspose(XMMatrixInverse(nullptr, Texturespace_to_Modelspace_Transform));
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

void RegularGrid_SpatialModel::UpdateModelTransform(long long  currenttime)
{
	if (transitioner.TransitionFinished())
	{
		return;
	}
	//TRM_utils::debug("Updating transform.");

	Transform_Transition::TransformState current_state = transitioner.CurrentTransform(currenttime);

	if (!Transform_Transition::ParametersValid(current_state.transform))
	{
		TRM_utils::debug("Invalid transform.");
		return;
	}

	//TRM_utils::debug("Orientation Forward: " + DXMathHelper::xmfloat3_tostring(current_state.transform.orientation.forward));
	//TRM_utils::debug("Orientation Up: " + DXMathHelper::xmfloat3_tostring(current_state.transform.orientation.up));
	//TRM_utils::debug("Camera Forward: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.forward));
	//TRM_utils::debug("Camera Up: " + DXMathHelper::xmfloat3_tostring(current_state.transform.camera.up));

	XMFLOAT3 inverse_center = DXMathHelper::xmfloat3_component_multiply(modelspace_model_center, -1.0f);

	const XMMATRIX translation_to_modelcenter = XMMatrixTranslationFromVector(XMLoadFloat3(&(inverse_center)));
	const XMMATRIX worldTranslation = XMMatrixTranslationFromVector(XMLoadFloat3(&(current_state.transform.position)));


	//TRM_utils::debug("World translation is " + TRM_utils::tostring(current_state.transform.position.x) + ", " +	TRM_utils::tostring(current_state.transform.position.y) + ", " + TRM_utils::tostring(current_state.transform.position.z));

	XMMATRIX modelRotation;
	XMMATRIX cameraDeRotation;

	XMFLOAT3 zero = XMFLOAT3(0, 0, 0);
	XMVECTOR eye = XMLoadFloat3(&zero);

	XMFLOAT3 testvec;
	float result;
	DXMathHelper::xmfloat3_cross(current_state.transform.orientation.forward, current_state.transform.orientation.up, &testvec);
	result = DXMathHelper::xmfloat3_length(testvec);
	//TRM_utils::debug(TRM_utils::tostring(result));
	if (result != 0.0f) //Protect against zeros
	{
		XMVECTOR focus = XMLoadFloat3(&current_state.transform.orientation.forward);
		XMVECTOR up = XMLoadFloat3(&current_state.transform.orientation.up);

		modelRotation = XMMatrixLookAtRH(eye, focus, up);
		//TRM_utils::debug("Successful orientation lookat.");
	}
	else
	{
		TRM_utils::debug("Failed orientation lookat.");
		modelRotation = XMMatrixIdentity();
	}

	DXMathHelper::xmfloat3_cross(current_state.transform.camera.forward, current_state.transform.camera.up, &testvec);
	result = DXMathHelper::xmfloat3_length(testvec);
	//TRM_utils::debug(TRM_utils::tostring(result));
	if (result != 0.0f) //Protect against zeros
	{
		XMVECTOR focus = XMLoadFloat3(&current_state.transform.camera.forward);
		XMVECTOR up = XMLoadFloat3(&current_state.transform.camera.up);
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
	dtransforms.worldToModel = XMMatrixTranspose(modelTransform);
	dtransforms.modelToWorld = XMMatrixTranspose(XMMatrixInverse(nullptr, modelTransform));

	XMMATRIX normalTransform;
	normalTransform = XMMatrixMultiply(modelRotation, cameraDeRotation);
	dtransforms.worldToModel_normal = XMMatrixTranspose(normalTransform);
	dtransforms.modelToWorld_normal = XMMatrixTranspose(XMMatrixInverse(nullptr, normalTransform));

	update_transform_buffer = true;
}

