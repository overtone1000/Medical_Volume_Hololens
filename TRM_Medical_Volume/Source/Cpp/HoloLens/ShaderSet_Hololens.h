#pragma once

#include "ProjectIncludes.h"
#include "..\Graphics\Common\ShaderSet.h"
#include "..\Medical_Volume\Medical_Volume.h"

class ShaderSet_Hololens :	public ShaderSet
{
public:
	ShaderSet_Hololens();
	~ShaderSet_Hololens();
	void InitializeAsynchronously(ID3D11Device* device, const D3D11_INPUT_ELEMENT_DESC* input_element_descs, int input_element_count, std::wstring vertexshaderfilename, std::wstring geometryshaderfilename, std::wstring pixelshaderfilename, bool VPRT);
	bool ResourcesInitialized();
private:
	bool vs_initialized = false;
	bool gs_initialized = false;
	bool ps_initialized = false;
	bool il_initialized = false;
};

