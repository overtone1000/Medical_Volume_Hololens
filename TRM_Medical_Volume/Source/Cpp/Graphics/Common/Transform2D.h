#pragma once

#include <d3d11_1.h>
#include <DirectXMath.h>
#include "..\D3D\TRM_D3D.h"

using namespace DirectX;

class Transform2D
{
public:
	struct TransformMatrices_2D
	{
		//in this context:
		//image space is 0,0 top left and width,height at bottom right
		//window space is 0,0 top left and width,height at bottom right
		//viewport space is -1,1 at top left and 1,-1 at bottom right
		XMMATRIX transform;
		XMMATRIX inverse; 
	};
	static_assert((sizeof(TransformMatrices_2D) % 16) == 0, "Constant Buffer size must be 16-byte aligned");
	ID3D11Buffer** GetMatricesForBuffer();
	TransformMatrices_2D* GetMatricesForCalculations();
	bool CalculateMatrices_Scale_Translate(XMFLOAT2 scale, XMFLOAT2 displacement);
	bool CalculateMatrices_Transform_Scale_Translate(TransformMatrices_2D * initial_transform, XMFLOAT2 scale, XMFLOAT2 translate);
	bool UpdateMatrixBuffers(ID3D11Device* dev);
protected:
	ID3D11Buffer* matrices_buffer = nullptr;
	TransformMatrices_2D matrices_for_D3D;
	TransformMatrices_2D matrices_for_shader;
	void CalculateDependentMatrices();
	
};