#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include "..\D3D\TRM_D3D.h"
#include <set>

using namespace DirectX;

namespace Spaces
{
	struct SpatialTransform
	{
		//in this context:
		//image space is 0,0 top left and width,height at bottom right
		//window space is 0,0 top left and width,height at bottom right
		//viewport space is -1,1 at top left and 1,-1 at bottom right
		XMMATRIX transform;
		XMMATRIX inverse;
	};
	struct TransformSet
	{
		TransformSet();
		TransformSet(XMMATRIX transform);
		SpatialTransform matrices_for_Cpp;
		SpatialTransform matrices_for_shader;
	};
	static_assert((sizeof(SpatialTransform) % 16) == 0, "Constant Buffer size must be 16-byte aligned");

	namespace SpaceBuilders
	{
		XMMATRIX Scale_Translate_2D(XMFLOAT2 scale, XMFLOAT2 translation);
	};

	class Space
	{
	public:
		ID3D11Buffer** GetMatricesForBuffer();
		SpatialTransform* GetMatricesForCalculations();
		bool SetTransform(XMMATRIX new_transform);
		bool UpdateBuffer(ID3D11Device* dev);
	protected:
		ID3D11Buffer* matrices_buffer = nullptr;
		TransformSet matrices;
	};

	class ParentSpace;

	class ChildSpace : public Space
	{
	private:
		XMMATRIX parent_transform=XMMatrixIdentity();
		XMMATRIX child_transform;
	public:
		bool SetTransform(XMMATRIX new_transform);
		bool SetParentTransform(XMMATRIX new_parent_transform);
	};

	class ParentSpace : public Space
	{
		std::set<ChildSpace*> children;
		void AddChild(ChildSpace* new_child);
		void RemoveChild(ChildSpace* child_to_remove);
		bool SetTransform(XMMATRIX new_transform);
		bool UpdateBuffer(ID3D11Device* dev);
	};
};