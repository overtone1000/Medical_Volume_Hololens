#include "Transform2D.h"


ID3D11Buffer ** Transform2D::GetMatricesForBuffer()
{
	return &matrices_buffer;
}

Transform2D::TransformMatrices_2D * Transform2D::GetMatricesForCalculations()
{
	return &matrices_for_D3D;
}

bool Transform2D::CalculateMatrices_Scale_Translate(XMFLOAT2 scale, XMFLOAT2 displacement)
{
	//x_displacement = 0;
	//y_displacement = 0.5;

	//viewport is (-1,1) in the top left and (1,-1) in the bottom right
	//XMMATRIX ortho_matrix = XMMatrixOrthographicRH(image_width, image_height, FLT_MIN, FLT_MAX);
	XMMATRIX scale_matrix = XMMatrixScaling(scale.x, scale.y, 1.0f);
	XMMATRIX translate_matrix = XMMatrixTranslation(displacement.x, displacement.y, 0.0f);
	matrices_for_D3D.transform = XMMatrixMultiply(scale_matrix, translate_matrix);
	CalculateDependentMatrices();
	return true;
}

bool Transform2D::CalculateMatrices_Transform_Scale_Translate(XMMATRIX * initial_transform, XMFLOAT2 scale, XMFLOAT2 translate)
{
	XMMATRIX scale_matrix = XMMatrixScaling(scale.x, scale.y, 1.0f);
	XMMATRIX translate_matrix = XMMatrixTranslation(translate.x, translate.y, 0.0f);
	
	matrices_for_D3D.transform = XMMatrixMultiply(scale_matrix, translate_matrix);
	matrices_for_D3D.transform = XMMatrixMultiply(matrices_for_D3D.transform, *initial_transform);
	
	//matrices_for_D3D.transform = *initial_transform;
	CalculateDependentMatrices();
	
	return true;
}

bool Transform2D::UpdateTransformBuffers(ID3D11Device* dev)
{
	//Now that the matrices are calculated, load them into the buffers.

	D3D11_BUFFER_DESC matrices_description;
	ZeroMemory(&matrices_description, sizeof(matrices_description));
	matrices_description.ByteWidth = sizeof(matrices_for_shader);
	matrices_description.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	matrices_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
	matrices_description.MiscFlags = 0;
	matrices_description.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA matrices_data;
	matrices_data.pSysMem = (const void*)(&matrices_for_shader);
	matrices_data.SysMemPitch = 0;
	matrices_data.SysMemSlicePitch = 0;

	ID3D11Buffer** buffer_matrices_pp = &(matrices_buffer);

	//TRM::Output::console("Creating buffers.");

	HRESULT result;

	result = dev->CreateBuffer(
		&matrices_description,
		&matrices_data,
		buffer_matrices_pp
	);

	if (FAILED(result))
	{
		TRM::Output::debug("Projection matrix buffer creation failed.");
		return false;
	}

	return true;
}

void Transform2D::CalculateDependentMatrices()
{
	matrices_for_D3D.inverse = XMMatrixInverse(nullptr, matrices_for_D3D.transform);
	matrices_for_shader.transform = XMMatrixTranspose(matrices_for_D3D.transform);
	matrices_for_shader.inverse = XMMatrixTranspose(matrices_for_D3D.inverse);
}