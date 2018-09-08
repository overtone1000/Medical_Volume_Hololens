#include "Spaces.h"


ID3D11Buffer ** Spaces::Space::GetMatricesForBuffer()
{
	return &matrices_buffer;
}

Spaces::SpatialTransform * Spaces::Space::GetMatricesForCalculations()
{
	return &(matrices.matrices_for_Cpp);
}

bool Spaces::Space::SetTransform(XMMATRIX new_transform)
{
	matrices = TransformSet(new_transform);
	return true;
}

XMMATRIX Spaces::SpaceBuilders::Scale_Translate_2D(XMFLOAT2 scale, XMFLOAT2 displacement)
{
	XMMATRIX scale_matrix = XMMatrixScaling(scale.x, scale.y, 1.0f);
	XMMATRIX translate_matrix = XMMatrixTranslation(displacement.x, displacement.y, 0.0f);

	return XMMatrixMultiply(scale_matrix, translate_matrix);
}

bool Spaces::Space::UpdateBuffer(ID3D11Device* dev)
{
	//Now that the matrices are calculated, load them into the buffers.

	D3D11_BUFFER_DESC matrices_description;
	ZeroMemory(&matrices_description, sizeof(matrices_description));
	matrices_description.ByteWidth = sizeof(matrices.matrices_for_shader);
	matrices_description.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	matrices_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
	matrices_description.MiscFlags = 0;
	matrices_description.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA matrices_data;
	matrices_data.pSysMem = (const void*)(&(matrices.matrices_for_shader));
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

Spaces::TransformSet::TransformSet()
{
	TransformSet(XMMatrixIdentity());
}

Spaces::TransformSet::TransformSet(XMMATRIX transform)
{
	matrices_for_Cpp.transform = transform;
	matrices_for_Cpp.inverse = XMMatrixInverse(nullptr, matrices_for_Cpp.transform);
	matrices_for_shader.transform = XMMatrixTranspose(matrices_for_Cpp.transform);
	matrices_for_shader.inverse = XMMatrixTranspose(matrices_for_Cpp.inverse);
}

bool Spaces::ChildSpace::SetTransform(XMMATRIX new_transform)
{
	child_transform = new_transform;

	return CalculateTransform();
}

bool Spaces::ChildSpace::SetParentTransform(XMMATRIX new_parent_transform)
{
	parent_transform = new_parent_transform;

	return CalculateTransform();
}

bool Spaces::ChildSpace::CalculateTransform()
{
	XMMATRIX total_transform = XMMatrixMultiply(child_transform, parent_transform);

	return Space::SetTransform(total_transform);
}

void Spaces::ParentSpace::AddChild(ChildSpace * new_child)
{
	children.insert(new_child);
}

void Spaces::ParentSpace::RemoveChild(ChildSpace * child_to_remove)
{
	children.erase(child_to_remove);
}

bool Spaces::ParentSpace::SetTransform(XMMATRIX new_transform)
{
	Space::SetTransform(new_transform);
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->SetParentTransform(new_transform);
	}
	return true;
}

bool Spaces::ParentSpace::UpdateBuffer(ID3D11Device * dev)
{
	Space::UpdateBuffer(dev);
	for (auto it = children.begin(); it != children.end(); it++)
	{
		(*it)->UpdateBuffer(dev);
	}
	return true;
}
