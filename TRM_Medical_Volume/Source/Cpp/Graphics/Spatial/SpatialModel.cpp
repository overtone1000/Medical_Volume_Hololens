#include "pch.h"
#include "SpatialModel.h"

const SpatialModel::PlaneCornerIndices SpatialModel::cornerplanes =
{
	SpatialModel::Plane(0,1,2),
	SpatialModel::Plane(4,5,6),
	SpatialModel::Plane(0,1,4),
	SpatialModel::Plane(2,3,6),
	SpatialModel::Plane(0,4,2),
	SpatialModel::Plane(1,5,3)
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

const XMFLOAT4 SpatialModel::texturespace_origin = XMFLOAT4(0.0, 0.0, 0.0, 1);
const XMFLOAT4 SpatialModel::texturespace_center = XMFLOAT4(0.5, 0.5, 0.5, 1);
const XMFLOAT3 SpatialModel::texturespace_dimensions = XMFLOAT3(1.0, 1.0, 1.0);

SpatialModel::SpatialParameters SpatialModel::texturespace_parameters;

void SpatialModel::InitializeTexurespaceParameters()
{
	texturespace_parameters.right_handed = true; //This is always true of DirectX
	//texturespace_parameters.center = XMLoadFloat4(&SpatialModel::texturespace_center);
	for (int n = 0; n < 8; n++)
	{
		texturespace_parameters.corners[n] = XMLoadFloat4(&SpatialModel::texturespace_corners[n]);
	}
}

void SpatialModel::ReleaseResources()
{
	if (m_modeltexturetransformbuffer) {
		m_modeltexturetransformbuffer->Release();
		m_modeltexturetransformbuffer = nullptr;
	}
	SpatialObject::ReleaseResources();
}

ID3D11Buffer ** SpatialModel::ModelTextureTransformBuffer()
{
	return &m_modeltexturetransformbuffer;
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
		TRM::Output::debug("Model texture transform buffer creation error.");
	}

	XMVECTOR model_center=XMLoadFloat4(&texturespace_center);
	model_center = XMVector4Transform(model_center, stransforms_for_DXfunctions.textureToModelspace);
	XMFLOAT3 model_center_xmf3;
	XMStoreFloat3(&model_center_xmf3, model_center);

	XMVECTOR model_corner;
	float radius = 0;
	for (int n = 0; n < 8; n++)
	{
		XMVECTOR model_corner = XMVector4Transform(XMLoadFloat4(&texturespace_corners[n]), stransforms_for_DXfunctions.textureToModelspace);
		XMVECTOR difference = XMVectorSubtract(model_corner, model_center);
		XMVECTOR length = XMVector3Length(difference);
		float len;
		XMStoreFloat(&len, length);
		if (len > radius) { radius = len; }
	}
	
	SpatialObject::InitializeSpatialObject(device, model_center_xmf3, radius);

	std::vector<IntersectableObject::Plane> planes_to_check;
	for (int n = 0; n < 6; n++)
	{
		IntersectableObject::Plane p;
		p.origin=modelspace_parameters.get_plane_point(n, 0);
		p.dim1 = modelspace_parameters.get_plane_point(n, 1);
		p.dim2 = modelspace_parameters.get_plane_point(n, 2);
		planes_to_check.push_back(p);
	}
	IntersectableObject::SetModelSpacePlanesToCheck(planes_to_check);
}






XMFLOAT3 SpatialModel::Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector)
{
	//TRM::Output::debug("Transform parameters for Voxelspace_To_Texturespace is defined but not checked.");

	//return TRM::DXMathHelper::Transform(voxelspace_vector, &Voxelspace_to_Texturespace_Transform);

	XMFLOAT3 retval;
	//Must add 0.5 to each component to point to the center of the voxel, since
	//this is actually where the corner of the marching cube is
	retval.x = (voxelspace_vector.x + 0.5) / this->model_parameters.voxelcounts[0];
	retval.y = (voxelspace_vector.y + 0.5) / this->model_parameters.voxelcounts[1];
	retval.z = (voxelspace_vector.z + 0.5) / this->model_parameters.voxelcounts[2];
	return retval;
}



bool SpatialModel::Texturespace_Modelspace_Handedness_IsOpposite()
{
	return texturespace_parameters.right_handed != modelspace_parameters.right_handed;
}









DirectX::XMMATRIX SpatialModel::CreateLinearTransform(XMFLOAT3 from_origin,
	XMFLOAT3 to_origin, XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions, XMFLOAT3 from_to_to_normals[3])
{
	DirectX::XMFLOAT4X4 retval;

	float from_orig_f[3];
	TRM::DXMathHelper::xmfloat3_to_float3(from_origin, from_orig_f);
	float from_dim_f[3];
	TRM::DXMathHelper::xmfloat3_to_float3(from_dimensions, from_dim_f);
	float to_orig_f[3];
	TRM::DXMathHelper::xmfloat3_to_float3(to_origin, to_orig_f);
	float to_dim_f[3];
	TRM::DXMathHelper::xmfloat3_to_float3(to_dimensions, to_dim_f);
	float from_to_to_norm_f[3][3];
	for (int n = 0; n <= 2; n++)
	{
		TRM::DXMathHelper::xmfloat3_to_float3(from_to_to_normals[n], from_to_to_norm_f[n]);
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
	TRM::Output::debug("Transform created.");
	return m_retval;
}