#include "pch.h"
#include "Button.h"

std::wstring Button::icon_directory = Windows::ApplicationModel::Package::Current->InstalledLocation->Path->Begin() + std::wstring(L"\\Icons\\");

void Button::AcquiredFocus(long long currenttime)
{
	state_mutex.lock();
	TRM::Output::debug("Button focused.");
	is_focused = true;
	UpdateIcon();
	state_mutex.unlock();
}

void Button::LostFocus(long long currenttime)
{
	state_mutex.lock();
	TRM::Output::debug("Button lost focus.");
	is_focused = false;
	is_pressed = false;
	UpdateIcon();
	state_mutex.unlock();
}

void Button::Pressed(long long currenttime)
{
	state_mutex.lock();
	if (is_focused)
	{
		TRM::Output::debug("Button pressed.");
		is_pressed = true;
		UpdateIcon();
	}
	state_mutex.unlock();
}

void Button::Released(long long currenttime)
{
	state_mutex.lock();
	TRM::Output::debug("Button released.");
	if (is_pressed)
	{
		is_pressed = false;
		SetToggle(!toggled_on); //No need to update icon, this will do it.

		//Perform button action
		action_handler->ButtonAction(currenttime, this);
	}
	state_mutex.unlock();
}

Button::Button(ID3D11Device * device, ButtonHandler* handler, ButtonParameters params, ButtonType type, bool devicesupportsVPRT, ViewProjection * view_projection) :
	mesh_texture(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK)
{
	this->button_type = type;
	action_handler = handler;

	toggleable = params.toggleable;

	//Rendering stuff
	this->view_projection = view_projection;
	InitializeShaders(device, devicesupportsVPRT);
	sampler = CreateSamplerState(device);
	InitializeMesh(device, params);

	//Create the blend state for depth buffering
	D3D11_BLEND_DESC BlendState;
	ZeroMemory(&BlendState, sizeof(D3D11_BLEND_DESC));
	for (int n = 0; n < 8; n++)
	{
		BlendState.RenderTarget[n].BlendEnable = TRUE;
		BlendState.RenderTarget[n].BlendOp = D3D11_BLEND_OP_ADD;
		BlendState.RenderTarget[n].BlendOpAlpha = D3D11_BLEND_OP_MAX;
		BlendState.RenderTarget[n].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		BlendState.RenderTarget[n].SrcBlend = D3D11_BLEND_SRC_ALPHA;
		BlendState.RenderTarget[n].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		BlendState.RenderTarget[n].SrcBlendAlpha = D3D11_BLEND_ONE;
		BlendState.RenderTarget[n].DestBlendAlpha = D3D11_BLEND_ONE;
	}
	DX::ThrowIfFailed(
		device->CreateBlendState(&BlendState, &g_pBlendState)
	);

	//Texture
	std::wstring icon_name = ButtonTypes::IconName(button_type);
	std::wstring base_texture_file = icon_directory + icon_name + (std::wstring)L"_base.png";
	std::wstring focused_texture_file = icon_directory + icon_name + (std::wstring)L"_focused.png";
	std::wstring pressed_texture_file = icon_directory + icon_name + (std::wstring)L"_pressed.png";
	std::wstring toggledon_texture_file = icon_directory + icon_name + (std::wstring)L"_toggledon.png";
	std::wstring toggledon_focused_texture_file = icon_directory + icon_name + (std::wstring)L"_toggledon_focused.png";
	std::wstring toggledon_pressed_texture_file = icon_directory + icon_name + (std::wstring)L"_toggledon_pressed.png";
	Create2DTextureFromFile(device, base_texture_file, &texture_base, &texture_base_resourceview);
	Create2DTextureFromFile(device, focused_texture_file, &texture_focused, &texture_focused_resourceview);
	Create2DTextureFromFile(device, pressed_texture_file, &texture_pressed, &texture_pressed_resourceview);
	
	if (toggleable)
	{
		Create2DTextureFromFile(device, toggledon_texture_file, &texture_toggledon_base, &texture_toggledon_base_resourceview);
		Create2DTextureFromFile(device, toggledon_focused_texture_file, &texture_toggledon_focused, &texture_toggledon_focused_resourceview);
		Create2DTextureFromFile(device, toggledon_pressed_texture_file, &texture_toggledon_pressed, &texture_toggledon_pressed_resourceview);
	}

	texture_resourceview = texture_base_resourceview;

	const CD3D11_BUFFER_DESC params_buffer_desc(sizeof(rend_params), D3D11_BIND_CONSTANT_BUFFER);
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&params_buffer_desc,
			nullptr,
			&rend_params_buffer
		)
	);

	//Spatial stuff
	float radius;
	radius = params.width / 2.0f;
	if (params.height / 2.0f > radius) { radius = params.height / 2.0f; }
	SpatialObject::InitializeSpatialObject(device, XMFLOAT3(0, 0, 0), radius);

	this->SetObjectCenter(XMFLOAT3(0, 0, 0));

	//model_pt.Set(XMFLOAT3(0, 0, 0), XMFLOAT3(0, 0, -1), XMFLOAT3(0, 1, 0));

	resources_initialized = true;
}

Button::~Button()
{
	ReleaseResources();
}

void Button::SetAnchor(SpatialObject * anchor)
{
	this->anchor = anchor;
}

void Button::ReleaseResources()
{
	IntersectableObject::ReleaseResources();

	if (g_pBlendState)
	{
		g_pBlendState->Release();
		g_pBlendState = nullptr;
	}
	if (sampler)
	{
		sampler->Release();
		sampler = nullptr;
	}
	if (texture_base)
	{
		texture_base->Release();
		texture_base = nullptr;
	}
	if (texture_base_resourceview)
	{
		texture_base_resourceview->Release();
		texture_base_resourceview = nullptr;
	}
	if (texture_focused)
	{
		texture_focused->Release();
		texture_focused = nullptr;
	}
	if (texture_focused_resourceview)
	{
		texture_focused_resourceview->Release();
		texture_focused_resourceview = nullptr;
	}
	if (texture_pressed)
	{
		texture_pressed->Release();
		texture_pressed = nullptr;
	}
	if (texture_pressed_resourceview)
	{
		texture_pressed_resourceview->Release();
		texture_pressed_resourceview = nullptr;
	}
	if (texture_toggledon_base)
	{
		texture_toggledon_base->Release();
		texture_toggledon_base = nullptr;
	}
	if (texture_toggledon_base_resourceview)
	{
		texture_toggledon_base_resourceview->Release();
		texture_toggledon_base_resourceview = nullptr;
	}
	if (texture_toggledon_focused)
	{
		texture_toggledon_focused->Release();
		texture_toggledon_focused = nullptr;
	}
	if (texture_toggledon_focused_resourceview)
	{
		texture_toggledon_focused_resourceview->Release();
		texture_toggledon_focused_resourceview = nullptr;
	}
	if (texture_toggledon_pressed)
	{
		texture_toggledon_pressed->Release();
		texture_toggledon_pressed = nullptr;
	}
	if (texture_toggledon_pressed_resourceview)
	{
		texture_toggledon_pressed_resourceview->Release();
		texture_toggledon_pressed_resourceview = nullptr;
	}
	mesh_texture.Release();

	if (rend_params_buffer)
	{
		rend_params_buffer->Release();
		rend_params_buffer = nullptr;
	}
}

void Button::Update(long long currenttime, XMFLOAT3 button_position, SpatialObject* parent_anchor, PerspectiveTransform* modelview, PerspectiveTransform* headview)
{
	if (!(rendering_enabled && resources_initialized))
	{
		return;
	}

	//XMFLOAT3 new_position_xm3 = anchor->GetObjectCenter(); //so this doesn't work because it's in the anchor's modelspace.
	//XMVECTOR new_position = XMLoadFloat3(&new_position_xm3);
	//new_position.m128_f32[3] = 1.0f;
	//new_position = XMVector4Transform(new_position, anchor->GetCurrentTransform().transform.position); //need to transform it. probably should move this to a function...
	//XMStoreFloat3(&new_position_xm3, new_position);

	PerspectiveTransform pseudo_headview;
	pseudo_headview.Set(headview->GetOrigin(), parent_anchor->HeadToObject(), TRM::DXMathHelper::xmfloat3_component_multiply(TRM::DXMathHelper::Constants::RightHandedCoordinateSystem::up,-1.0f)); //Buttons shouldn't rotate with the user's head. This should probably be a generalized feature of spatial objects instead of a little hack right here.

	Transform_Transition::TransformParameters tp;
	tp.position = button_position;
	//tp.head_view_when_positioned = *headview;
	tp.head_view_when_positioned = pseudo_headview;
	tp.inherent_model_rotation = *modelview;
	SpatialObject::SetTransform(&tp, currenttime, 0);
	
	IntersectableObject::Update(currenttime, headview);


	/*
	XMFLOAT3 new_position_xm3 = anchor->GetObjectCenter(); //so this doesn't work because it's in the anchor's modelspace.
	XMVECTOR new_position = XMLoadFloat3(&new_position_xm3);
	new_position.m128_f32[3] = 1.0f;
	new_position = XMVector4Transform(new_position, anchor->dtransforms_for_DXfunctions.objectToWorld); //need to transform it. probably should move this to a function...
	XMStoreFloat3(&new_position_xm3, new_position);
	XMVECTOR forward; XMVECTOR up;
	forward = XMLoadFloat3(&(headview->GetForward()));
	up = XMLoadFloat3(&(headview->GetUp()));
	XMVECTOR right = XMVector3Cross(forward, up);
	right = XMVector3Normalize(right);
	XMFLOAT3 right_xmf3;
	XMStoreFloat3(&right_xmf3, right);
	right_xmf3.x *= 0.5;
	right_xmf3.y *= 0.5;
	right_xmf3.z *= 0.5;
	XMFLOAT3 final_position = TRM::DXMathHelper::xmfloat3_component_add(new_position_xm3, right_xmf3);
	
	SpatialObject::SetPosition_NoTransition(final_position);
	SpatialObject::UpdateCurrentTime(currenttime);
	IntersectableObject::Update(headview);
	*/
	
}

void Button::UpdateBuffers(ID3D11DeviceContext * deviceContext)
{
	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr)
	{
		// Update the view and projection matrices.
		if (rend_params_buffer != nullptr)
		{
			deviceContext->UpdateSubresource(
				rend_params_buffer,
				0,
				nullptr,
				&rend_params,
				0,
				0
			);
		}
	}
}

void Button::Render(ID3D11DeviceContext* deviceContext)
{
	if (!(rendering_enabled && resources_initialized))
	{
		return;
	}

	UpdateBuffers(deviceContext);

	SpatialObject::UpdateSpatialBuffer(deviceContext);

	float bf[4] = { 0, 0, 0, 0 };
	UINT sampleMask = 0xffffffff;
	deviceContext->OMSetBlendState(g_pBlendState, bf, sampleMask);

	t_shader.PushToContext(deviceContext);
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, view_projection->Viewport());

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, SpatialObject::ModelWorldTransformBuffer());
	//deviceContext->VSSetConstantBuffers(0, 1, anchor->ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());

	deviceContext->PSSetConstantBuffers(0, 1, SpatialObject::ModelWorldTransformBuffer());
	//deviceContext->VSSetConstantBuffers(0, 1, anchor->ModelWorldTransformBuffer());
	deviceContext->PSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());
	//deviceContext->PSSetConstantBuffers(2, 1, t3D->get_windowbuffer_pp());
	deviceContext->PSSetConstantBuffers(2, 1, &rend_params_buffer);

	deviceContext->PSSetShaderResources(0, 1, &texture_resourceview);
	deviceContext->PSSetSamplers(0, 1, &sampler);

	mesh_texture.Render(deviceContext, 2);
}

ButtonType Button::GetButtonType()
{
	return button_type;
}

bool Button::ToggledOn()
{
	return toggled_on;
}

void Button::SetToggle(bool toggle)
{
	if (toggleable)
	{
		toggled_on = toggle;
	}
	UpdateIcon(); //Update regardless of toggleable so this function can be used in the "SourceReleased" function to call UpdateIcon
}

void Button::UpdateIcon()
{
	if (toggled_on)
	{
		if (is_pressed)
		{
			texture_resourceview = texture_toggledon_pressed_resourceview;
		}
		else if (is_focused)
		{
			texture_resourceview = texture_toggledon_focused_resourceview;
		}
		else
		{
			texture_resourceview = texture_toggledon_base_resourceview;
		}
	}
	else
	{
		if (is_pressed)
		{
			texture_resourceview = texture_pressed_resourceview;
		}
		else if (is_focused)
		{
			texture_resourceview = texture_focused_resourceview;
		}
		else
		{
			texture_resourceview = texture_base_resourceview;
		}
	}
}



void Button::InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT)
{
	std::wstring vertexShaderFileName_texture = devicesupportsVPRT ? L"ms-appx:///UI_Texture_VPRTvs.cso" : L"ms-appx:///UI_Texture_vs.cso";
	std::wstring pixelShaderFileName_texture = L"ms-appx:///UI_Texture_ps.cso";
	std::wstring geometryShaderFileName_texture = L"ms-appx:///UI_Texture_gs.cso";

	D3D11_INPUT_ELEMENT_DESC pos;
	pos.SemanticName = "POSITION";
	pos.SemanticIndex = 0;
	pos.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	pos.InputSlot = 0;
	pos.AlignedByteOffset = 0;
	pos.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	pos.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC tex;
	tex.SemanticName = "TEXCOORD";
	tex.SemanticIndex = 0;
	tex.Format = DXGI_FORMAT_R32G32_FLOAT;
	tex.InputSlot = 0;
	tex.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	tex.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	tex.InstanceDataStepRate = 0;

	static const D3D11_INPUT_ELEMENT_DESC textureinputelements[] =
	{
		pos,
		tex
	};
	t_shader.InitializeAsynchronously(device, textureinputelements, ARRAYSIZE(textureinputelements), vertexShaderFileName_texture, geometryShaderFileName_texture, pixelShaderFileName_texture, devicesupportsVPRT);

}

ID3D11SamplerState* Button::CreateSamplerState(ID3D11Device* dev)
{
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = 0; //D3D11_FLOAT32_MAX;

	ID3D11SamplerState* retval;
	dev->CreateSamplerState(&samplerDesc, &retval);
	return retval;
}

void Button::Create2DTextureFromFile(ID3D11Device * device, std::wstring filename, ID3D11Texture2D** texture, ID3D11ShaderResourceView** resourceview)
{
	IWICImagingFactory *pFactory = nullptr;
	IWICBitmapDecoder *pDecoder = nullptr;
	IWICBitmapFrameDecode* pFrame = nullptr;
	WICPixelFormatGUID format;

	HRESULT hr;
	
	hr = CoCreateInstance(
		CLSID_WICImagingFactory,
		NULL,
		CLSCTX_INPROC_SERVER,
		IID_IWICImagingFactory,
		(LPVOID*)&pFactory
	);

	hr = pFactory->CreateDecoderFromFilename(
		filename.c_str(),
		NULL,
		GENERIC_READ,
		WICDecodeMetadataCacheOnDemand,
		&pDecoder);
	
	hr = pDecoder->GetFrame(
		NULL,
		&pFrame);

	hr = pFrame->GetPixelFormat(&format);

	DXGI_FORMAT dxgiform = DXGI_FORMAT_R32G32B32A32_FLOAT;
	unsigned int bytespp = 16;

	if(format==GUID_WICPixelFormat128bppRGBAFloat)
	{
		dxgiform = DXGI_FORMAT_R32G32B32A32_FLOAT;
		bytespp = 16;
	}
	else if(format == GUID_WICPixelFormat96bppRGBFloat)
	{
		dxgiform = DXGI_FORMAT_R32G32B32_FLOAT;
		bytespp = 12;
	}
	else if (format == GUID_WICPixelFormat24bppBGR)
	{
		//BMPs made in paint are this
		dxgiform = DXGI_FORMAT_R8G8B8A8_UNORM; //incorrect
		bytespp = 4;
	}
	else if (format == GUID_WICPixelFormat32bppBGRA)
	{
		//PNGs made in paint are this
		dxgiform = DXGI_FORMAT_B8G8R8A8_UNORM;
		bytespp = 4;
	}
	else
	{
		dxgiform = DXGI_FORMAT_B8G8R8A8_UNORM;
		bytespp = 4;
	}

	D3D11_TEXTURE2D_DESC pDesc;
	hr = pFrame->GetSize(&pDesc.Width, &pDesc.Height);
	//pDesc.Width = 
	//pDesc.Height = imagedata.height;
	pDesc.MipLevels = 1;
	pDesc.ArraySize = 1;
	pDesc.Format = dxgiform;
	pDesc.SampleDesc.Count = 1;
	pDesc.SampleDesc.Quality = 0;
	pDesc.Usage = D3D11_USAGE_IMMUTABLE;
	pDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc.CPUAccessFlags = 0; //0 for no access
	pDesc.MiscFlags = 0; //was 0 in old program

						 
						 //UINT bytespervoxel = data.pixelsize; //not very elegant, may need to make image_data a class?
						 //UINT row_byte_pitch = data.width*bytespervoxel;
						 //UINT imagepitch = data.width*data.height*bytespervoxel;
						 

						 //For immutable resources, pInitialData must be populated.
	D3D11_SUBRESOURCE_DATA pInitialData[1]; 
	pInitialData[0].SysMemPitch = bytespp*pDesc.Width;
	pInitialData[0].SysMemSlicePitch = pInitialData[0].SysMemPitch*pDesc.Height;

	unsigned char* init_data = new unsigned char[pInitialData[0].SysMemSlicePitch];

	hr = pFrame->CopyPixels(NULL, pInitialData[0].SysMemPitch, pInitialData[0].SysMemSlicePitch, init_data);

	//Set the pointer for the D3D11_SUBRESOURCE_DATA to the pixel data
	pInitialData[0].pSysMem = init_data;

	//Create the Texture2D resource
	TRM::Output::debug("Creating Texture2D");
	HRESULT res = device->CreateTexture2D(&pDesc, pInitialData, texture);
	if (res != 0)
	{
		TRM::Output::debug("Error: Problem with texture 2D creation");
	}

	delete[] init_data;

	// Setup the shader resource view description.
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = pDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MostDetailedMip = 0;
	srvDesc.Texture2D.MipLevels = -1;

	// Create the shader resource view for the texture.
	TRM::Output::debug("Creating Texture2D resource view");
	res = device->CreateShaderResourceView(*texture, &srvDesc, resourceview);
	if (res != 0)
	{
		TRM::Output::debug("Error: Problem with texture 2D resource view creation");
	}
}

void Button::InitializeMesh(ID3D11Device * device, ButtonParameters params)
{
	mesh_texture.Clear();
	std::vector<VertexType_tex> vertices;
	std::vector<unsigned long> indices;
	VertexType_tex vert;
	vert.position = XMFLOAT3(-params.width / 2.0f, -params.height / 2.0f, 0);
	vert.texture = XMFLOAT2(0, 0);
	vertices.push_back(vert);
	vert.position = XMFLOAT3(params.width / 2.0f, -params.height / 2.0f, 0);
	vert.texture = XMFLOAT2(1, 0);
	vertices.push_back(vert);
	vert.position = XMFLOAT3(-params.width / 2.0f, params.height / 2.0f, 0);
	vert.texture = XMFLOAT2(0, 1);
	vertices.push_back(vert);
	vert.position = XMFLOAT3(params.width / 2.0f, params.height / 2.0f, 0);
	vert.texture = XMFLOAT2(1, 1);
	vertices.push_back(vert);

	indices.push_back(0);
	indices.push_back(1);
	indices.push_back(2);
	indices.push_back(2);
	indices.push_back(1);
	indices.push_back(3);

	mesh_texture.Update(device, vertices, indices);

	std::vector<IntersectableObject::Plane> planes_to_check;
	Plane p;
	p.origin = XMFLOAT3(-params.width / 2.0f, -params.height / 2.0f, 0);
	p.dim1 = XMFLOAT3(params.width / 2.0f, -params.height / 2.0f, 0);
	p.dim2 = XMFLOAT3(-params.width / 2.0f, params.height / 2.0f, 0);
	planes_to_check.push_back(p);
	IntersectableObject::SetModelSpacePlanesToCheck(planes_to_check);
}

void Button::SetAlpha(float alpha)
{
	rend_params.alpha = alpha;
}