#pragma once

#include "d3d11_1.h"
#include "TRM_utils.h"
#include "ShaderSet_Hololens.h"
#include "Mesh.h"
#include "math.h"

class Holographic_Cursor
{

public:
	Holographic_Cursor();
	~Holographic_Cursor();
	//Primary Functions
	void InitializeAsynchronously(ID3D11Device* device, bool devicesupportsVPRT, ViewProjection* view_projection);
	void Initialize(ID3D11Device* device, bool devicesupportsVPRT, ViewProjection* view_projection);
	bool Initialized();
	void Render(ID3D11DeviceContext* deviceContext);
	void Update(ID3D11Device* device, XMFLOAT3 head_position, XMFLOAT3 gaze_direction, XMFLOAT3 head_up_direction, long long currenttime); //Currently, this looks unnecessary.
	//Gets rid of all created resources
	void ReleaseResources();

private:
	std::thread initialization_thread;
	bool initialized = false;
	bool context_initialized = false;
	bool rendering_enabled = true;
	void BuildCursor(ID3D11Device * device);

	D3D11_VIEWPORT current_vp;
	ViewProjection* view_projection;

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct Holographic_Cursor_constantbuffer
	{
		XMFLOAT3 head_position;
		float packing1;
		XMFLOAT3 gaze_direction;
		float packing2;
		XMFLOAT3 head_up_direction;
		float packing3;
		float pos_lerp;
		float col_lerp;
		float distance;
		float packing4;
	};
	static_assert((sizeof(Holographic_Cursor_constantbuffer) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");
	Holographic_Cursor_constantbuffer Holographic_Cursorcbuff;
	ID3D11Buffer* p_Holographic_Cursor_constantbuffer;

	ShaderSet_Hololens ctriangle_shader_hl;
	struct VertexType_col
	{
		XMFLOAT2 pos0;
		XMFLOAT2 pos1;
		XMFLOAT4 color0;
		XMFLOAT4 color1;
	};
	Mesh<VertexType_col> cursor;
	Mesh<VertexType_col> test;

	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);
};