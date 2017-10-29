#include "pch.h"
#include "Holographic_Cursor.h"

Holographic_Cursor::Holographic_Cursor():
	cursor(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST,D3D11_CULL_MODE::D3D11_CULL_NONE),
	test(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_NONE)
{
}

Holographic_Cursor::~Holographic_Cursor()
{
	ReleaseResources();
}

void Holographic_Cursor::InitializeAsynchronously(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection* view_projection)
{
	if (initialization_thread.joinable())
	{
		initialization_thread.join();
	}

	initialization_thread = std::thread(&Holographic_Cursor::Initialize, this, device, devicesupportsVPRT, view_projection); //This is how a non-static member function of an instance must be called
}

void Holographic_Cursor::Initialize(ID3D11Device * device, bool devicesupportsVPRT, ViewProjection* view_projection)
{
	initialized = false;
	context_initialized = false;
	ReleaseResources();

	this->view_projection = view_projection;

	InitializeShaders(device, devicesupportsVPRT);

	CD3D11_BUFFER_DESC Holographic_Cursorcbuff_desc;
	Holographic_Cursorcbuff_desc.ByteWidth = sizeof(Holographic_Cursor_constantbuffer);
	Holographic_Cursorcbuff_desc.Usage = D3D11_USAGE_DYNAMIC;
	Holographic_Cursorcbuff_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	Holographic_Cursorcbuff_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	Holographic_Cursorcbuff_desc.MiscFlags = 0; //was 0 in old program
	HRESULT hr = device->CreateBuffer(&Holographic_Cursorcbuff_desc, nullptr, &p_Holographic_Cursor_constantbuffer);
	if (hr != S_OK)
	{
		TRM_utils::debug("Buffer creation failed.");
	}

	initialized = true;
}

bool Holographic_Cursor::Initialized()
{
	return initialized;
}

void Holographic_Cursor::Render(ID3D11DeviceContext * deviceContext)
{
	if (!rendering_enabled)
	{
		return;
	}

	// Loading is asynchronous. Resources must be created before drawing can occur.
	if (!initialized)
	{
		return;
		TRM_utils::debug("Holographic_Cursor initialization isn't complete.");
	}

	ctriangle_shader_hl.PushToContext(deviceContext);

	//Update the constant buffer before loading it
	D3D11_MAPPED_SUBRESOURCE mapped;
	deviceContext->Map(p_Holographic_Cursor_constantbuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	memcpy(mapped.pData, &Holographic_Cursorcbuff, sizeof(Holographic_Cursorcbuff));
	deviceContext->Unmap(p_Holographic_Cursor_constantbuffer, 0);

	//TRM_utils::debug("Setting context.");
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, view_projection->Viewport());

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, &p_Holographic_Cursor_constantbuffer);
	deviceContext->VSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());

	cursor.Render(deviceContext, 2);
	//test.Render(deviceContext, 2);
}

void Holographic_Cursor::Update(ID3D11Device * device, XMFLOAT3 head_position, XMFLOAT3 gaze_direction, XMFLOAT3 head_up_direction, float intersection_distance, long long currenttime)
{
	if (!initialized)
	{
		return;
	}

	if (current_vp != *(view_projection->Viewport())
		//vp.TopLeftX != new_vp->TopLeftX ||
		//vp.TopLeftY != new_vp->TopLeftY ||
		//vp.Width != new_vp->Width ||
		//vp.Height != new_vp->Height
		)
	{
		current_vp = *(view_projection->Viewport());
		BuildCursor(device);
	}

	/*
	double milliseconds = double(currenttime / 1000);
	Holographic_Cursorcbuff.col_lerp = (1.0 + sin(milliseconds / 3000.0f)) / 2.0;
	//Holographic_Cursorcbuff.position_lerp = (1.0+sin(milliseconds /1000.0f))/2.0;
	Holographic_Cursorcbuff.pos_lerp = (1.0+sin(milliseconds / 2000.0f)) / 2.0;
	Holographic_Cursorcbuff.distance = (1.0 + sin(milliseconds / 5000.0f)) / 2.0 + 2.0;
	Holographic_Cursorcbuff.head_position = head_position;
	Holographic_Cursorcbuff.gaze_direction = gaze_direction;
	Holographic_Cursorcbuff.head_up_direction = head_up_direction;
	Holographic_Cursorcbuff.alpha = (1.0 + sin(milliseconds / 2000.0f)) / 2.0;
	*/

	
	Holographic_Cursorcbuff.alpha = show.Sinusoidal_Progress(currenttime);
	Holographic_Cursorcbuff.col_lerp = 0.0;
	Holographic_Cursorcbuff.pos_lerp = click.Sinusoidal_Progress(currenttime);
	Holographic_Cursorcbuff.distance = intersection_distance;
	Holographic_Cursorcbuff.head_position = head_position;
	Holographic_Cursorcbuff.gaze_direction = gaze_direction;
	Holographic_Cursorcbuff.head_up_direction = head_up_direction;
	
}

void Holographic_Cursor::ReleaseResources()
{
	cursor_mutex.lock();
	ctriangle_shader_hl.Shutdown();
	cursor_mutex.unlock();
}

void Holographic_Cursor::ClickDown(long long current_time)
{
	cursor_mutex.lock();
	click.StartForwardAction(current_time);
	cursor_mutex.unlock();
}

void Holographic_Cursor::ClickRelease(long long current_time)
{
	cursor_mutex.lock();
	click.StartReverseAction(current_time);
	cursor_mutex.unlock();
}

void Holographic_Cursor::ShowCursor(long long current_time)
{
	cursor_mutex.lock();
	show.StartForwardAction(current_time);
	cursor_mutex.unlock();
}

void Holographic_Cursor::HideCursor(long long current_time)
{
	cursor_mutex.lock();
	show.StartReverseAction(current_time);
	cursor_mutex.unlock();
}

void Holographic_Cursor::BuildCursor(ID3D11Device * device)
{
	//Build cursor
	float h_w = view_projection->Viewport()->Height / view_projection->Viewport()->Width;
	XMFLOAT2 screen_center;
	//screen_center = XMFLOAT2(view_projection->Viewport()->TopLeftX + view_projection->Viewport()->Width / 2.0, view_projection->Viewport()->TopLeftY + view_projection->Viewport()->Height / 2.0);
	screen_center = XMFLOAT2(0, 0);
	float cursor_middle_radius = 0.005;
	float cursor_outer_radius = cursor_middle_radius*2;
	float cursor_innter_radius = 0;
	float rad = 0;
	const int sections = 20;
	std::vector<VertexType_col> vertices;
	std::vector<unsigned long> indices;
	for (int n = 0; n < sections; n++)
	{
		rad = n*XM_PI*2.0f / sections;
		VertexType_col next_vertex;

		//this is the middle row that won't move
		next_vertex.pos0.x = screen_center.x + sin(rad)*cursor_middle_radius;
		next_vertex.pos0.y = screen_center.y + cos(rad)*cursor_middle_radius;
		next_vertex.pos1 = next_vertex.pos0;
		next_vertex.color0 = XMFLOAT4(1, 1, 1, 1);
		next_vertex.color1 = XMFLOAT4(0, 0, 1, 1);
		vertices.push_back(next_vertex);

		//This is the outer row that will move to the inner row
		next_vertex.pos0.x = screen_center.x + sin(rad)*cursor_outer_radius;
		next_vertex.pos0.y = screen_center.y + cos(rad)*cursor_outer_radius;
		next_vertex.pos1.x = screen_center.x + sin(rad)*cursor_innter_radius;
		next_vertex.pos1.y = screen_center.y + cos(rad)*cursor_innter_radius;
		vertices.push_back(next_vertex);
	}

	for (int n = 0; n < sections; n++)
	{
		int nextn = 2 * n + 2;
		if (nextn >= vertices.size())
		{
			nextn = 0;
		}
		indices.push_back(2 * n + 0);
		indices.push_back(2 * n + 1);
		indices.push_back(nextn);

		indices.push_back(nextn);
		indices.push_back(2 * n + 1);
		indices.push_back(nextn + 1);
	}

	cursor.Update(device, vertices, indices);

	vertices.clear();
	indices.clear();

	VertexType_col nextvert;
	nextvert.pos0 = XMFLOAT2(-0.25, 0);
	nextvert.pos1 = XMFLOAT2(-0.35, 0);
	nextvert.color0 = XMFLOAT4(1, 0, 0, 1);
	nextvert.color1 = XMFLOAT4(0, 0, 1, 1);
	vertices.push_back(nextvert);
	nextvert.pos0 = XMFLOAT2(0.25, 0);
	nextvert.pos1 = XMFLOAT2(0.35, 0);
	vertices.push_back(nextvert);
	nextvert.pos0 = XMFLOAT2(0, 1);
	nextvert.pos1 = XMFLOAT2(0, 0.75);
	vertices.push_back(nextvert);
	indices.push_back(0);
	indices.push_back(1);
	indices.push_back(2);
	indices.push_back(0);
	indices.push_back(2);
	indices.push_back(1);
	test.Update(device, vertices, indices);
}

void Holographic_Cursor::InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT)
{
	// On devices that do support the D3D11_FEATURE_D3D11_OPTIONS3::
	// VPAndRTArrayIndexFromAnyShaderFeedingRasterizer optional feature
	// we can avoid using a pass-through geometry shader to set the render
	// target array index, thus avoiding any overhead that would be 
	// incurred by setting the geometry shader stage.
	//std::wstring vertexShaderFileName = m_usingVprtShaders ? L"ms-appx:///VprtVertexShader.cso" : L"ms-appx:///VertexShader.cso";

	D3D11_INPUT_ELEMENT_DESC pos0;
	pos0.SemanticName = "POSITION";
	pos0.SemanticIndex = 0;
	pos0.Format = DXGI_FORMAT_R32G32_FLOAT;
	pos0.InputSlot = 0;
	pos0.AlignedByteOffset = 0;
	pos0.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	pos0.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC pos1;
	pos1.SemanticName = "POSITION";
	pos1.SemanticIndex = 1;
	pos1.Format = DXGI_FORMAT_R32G32_FLOAT;
	pos1.InputSlot = 0;
	pos1.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	pos1.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	pos1.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC col0;
	col0.SemanticName = "COLOR";
	col0.SemanticIndex = 0;
	col0.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	col0.InputSlot = 0;
	col0.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	col0.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	col0.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC col1;
	col1.SemanticName = "COLOR";
	col1.SemanticIndex = 1;
	col1.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	col1.InputSlot = 0;
	col1.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	col1.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	col1.InstanceDataStepRate = 0;

	std::wstring vertexShaderFileName_color = devicesupportsVPRT ? L"ms-appx:///Cursor_Color_VPRTVertexShader.cso" : L"ms-appx:///Cursor_Color_VertexShader.cso";
	std::wstring pixelShaderFileName_color = L"ms-appx:///Cursor_Color_PixelShader.cso";
	std::wstring geometryShaderFileName_color = L"ms-appx:///Cursor_Color_TriangleGeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC inputelements[] =
	{
		pos0,
		pos1,
		col0,
		col1
	};
	ctriangle_shader_hl.InitializeAsynchronously(device, inputelements, ARRAYSIZE(inputelements), vertexShaderFileName_color, geometryShaderFileName_color, pixelShaderFileName_color, devicesupportsVPRT);
}
