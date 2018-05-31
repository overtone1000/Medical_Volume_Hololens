#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <directxmath.h>
#include <fstream>
#include "..\..\Common\TRM_utils.h"

using namespace DirectX;
//using namespace std;

class shaderbase
{
protected:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
	};
	void OutputShaderErrorMessage(ID3D10Blob*, HWND, WCHAR*);

public:
	shaderbase();
	~shaderbase();

private:
	
};

