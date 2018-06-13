#include "HLC_ImageStream.h"

HLC_ImageStream::HLC_ImageStream():
	tri_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_BACK),
	texture_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_BACK)
{
	
}

HLC_ImageStream::~HLC_ImageStream()
{
	ReleaseResources();
}

void HLC_ImageStream::ReleaseResources()
{
	if (texture)
	{
		texture->Release();
		texture = nullptr;
	}
	if (texture_resourceview)
	{
		texture_resourceview->Release();
		texture = nullptr;
	}
	if (sampler)
	{
		sampler->Release();
		sampler = nullptr;
	}
}

bool HLC_ImageStream::Initialize(ID3D11Device* device)
{

	//Create color shaders
	std::wstring dir = TRM::FileSystem::Exe_Dir();
	std::wstring ps_filename = dir+L"Color_PS.cso";
	std::wstring vs_filename = dir+L"Color_VS.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC color_input_description;
	color_input_description.SemanticName = "COLOR";
	color_input_description.SemanticIndex = 0;
	color_input_description.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	color_input_description.InputSlot = 0;
	color_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	color_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	color_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> colorinputelements =
	{
		vertex_input_description,
		color_input_description
	};

	if (!color_shader.Initialize(device, colorinputelements, ps_filename, vs_filename))
	{
		return false;
	}


	//Create texture shaders
	ps_filename = dir + L"Texture_PS.cso";
	vs_filename = dir + L"Texture_VS.cso";

	D3D11_INPUT_ELEMENT_DESC texture_input_description;
	texture_input_description.SemanticName = "TEXCOORD";
	texture_input_description.SemanticIndex = 0;
	texture_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	texture_input_description.InputSlot = 0;
	texture_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	texture_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	texture_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> textureinputelements =
	{
		vertex_input_description,
		texture_input_description
	};

	if (!texture_shader.Initialize(device, textureinputelements, ps_filename, vs_filename))
	{
		return false;
	}

	//Create sampler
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
	samplerDesc.MaxLOD = 0;

	ID3D11SamplerState* retval;
	device->CreateSamplerState(&samplerDesc, &retval);

	//Create Texture from file
	std::wstring image_file = dir + L"..\\..\\Holographic_Testing02_SpatialMapping\\cpp\\Assets\\splash-sdk.scale-400.png";
	bool result;
	result = TRM::D3D::Textures::Create2DTextureFromFile(device, image_file, &texture, &texture_resourceview);
	if (!result)
	{
		TRM::Output::debug("Coulnd't create texture from file.");
		return false;
	}
	D3D11_TEXTURE2D_DESC desc;
	texture->GetDesc(&desc);

	Image_Resized(desc.Width, desc.Height);

	return true;
}

void HLC_ImageStream::Update(ID3D11Device* device)
{
	if (update_matrices_flag)
	{
		D3D11_BUFFER_DESC matrices_description;
		ZeroMemory(&matrices_description, sizeof(matrices_description));
		matrices_description.ByteWidth = sizeof(matrices_for_HLSL);
		matrices_description.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
		matrices_description.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
		matrices_description.MiscFlags = 0;
		matrices_description.CPUAccessFlags = 0;

		D3D11_SUBRESOURCE_DATA matrices_data;
		matrices_data.pSysMem = (const void*)(&matrices_for_HLSL);
		matrices_data.SysMemPitch = 0;
		matrices_data.SysMemSlicePitch = 0;

		ID3D11Buffer** buffer_matrices_pp = &(matrices_buffer);

		TRM::Output::console("Creating buffers.");

		HRESULT result;

		result = device->CreateBuffer(
			&matrices_description,
			&matrices_data,
			buffer_matrices_pp
		);
		if (FAILED(result))
		{
			TRM::Output::debug("Projection matrix buffer creation failed.");
		}

		update_matrices_flag = false;
	}

	if (update_mesh_flag)
	{
		//float half_x;
		//float half_y;
		//float image_ratio = (float)image_width / (float)image_height;
		//float window_ratio = (float)window_width / (float)window_height;
		//if (image_ratio>window_ratio)
		//{
		//	half_x = (float)(window_width) / 2.0f;
		//	half_y = half_x/image_ratio;
		//}
		//else
		//{
		//	half_y = (float)(window_height) / 2.0f;
		//	half_x = half_y*image_ratio;
		//}

		tri_mesh.Clear();

		std::vector<VertexType_col> vertices;
		std::vector<VertexType_tex> vertices_tex;
		std::vector<unsigned long> indices;

		VertexType_col vert;
		VertexType_tex vert_tex;

		vert.color = XMFLOAT4(1, 0, 0, 1);
		vert_tex.tex = XMFLOAT2(0, 0);
		vert.position = XMFLOAT3(0, 0, 0);
		vert_tex.position = vert.position;
		vertices.push_back(vert);
		vertices_tex.push_back(vert_tex);

		vert.color = XMFLOAT4(0, 1, 0, 1);
		vert_tex.tex = XMFLOAT2(1, 0);
		vert.position = XMFLOAT3(image_width, 0, 0);
		vert_tex.position = vert.position;
		vertices.push_back(vert);
		vertices_tex.push_back(vert_tex);

		vert.color = XMFLOAT4(0, 0, 1, 1);
		vert_tex.tex = XMFLOAT2(0, 1);
		vert.position = XMFLOAT3(0, image_height, 0);
		vert_tex.position = vert.position;
		vertices.push_back(vert);
		vertices_tex.push_back(vert_tex);

		vert.color = XMFLOAT4(1, 1, 1, 1);
		vert_tex.tex = XMFLOAT2(1, 1);
		vert.position = XMFLOAT3(image_width, image_height, 0);
		vert_tex.position = vert.position;
		vertices.push_back(vert);
		vertices_tex.push_back(vert_tex);

		indices.push_back(0);
		indices.push_back(1);
		indices.push_back(2);
		indices.push_back(2);
		indices.push_back(1);
		indices.push_back(3);

		tri_mesh.Update(device, vertices, indices);
		texture_mesh.Update(device, vertices_tex, indices);
		update_mesh_flag = false;
	}
}

void HLC_ImageStream::Render(ID3D11DeviceContext* context, ID3D11Buffer* projection_matrices)
{
	context->VSSetConstantBuffers(0, 1, &matrices_buffer);

	color_shader.PushToContext(context);

	
	//context->PSSetConstantBuffers(0, 1, &projection_matrices);

	//tri_mesh.Render(context, 1);

	texture_shader.PushToContext(context);
	context->PSSetSamplers(0,1,&sampler);
	context->PSSetShaderResources(0, 1, &texture_resourceview);
	texture_mesh.Render(context, 1);
}

void HLC_ImageStream::Window_Resized(int width, int height)
{
	window_width = width;
	window_height = height;
	CalculateMatrices();
}

void HLC_ImageStream::Image_Resized(int width, int height)
{
	image_width = width;
	image_height = height;
	CalculateMatrices();
	update_mesh_flag = true;
}

ID3D11Buffer * HLC_ImageStream::GetMatrices()
{
	return matrices_buffer;
}

bool HLC_ImageStream::CalculateMatrices()
{
	float win_im_scale;
	XMFLOAT2 win_im_displacement;

	XMFLOAT2 scale;
	XMFLOAT2 displacement;
	
	float image_ratio = (float)image_width / (float)image_height;
	float window_ratio = (float)window_width / (float)window_height;

	if (image_ratio>window_ratio)
	{
		//In this case, the image x:y ratio is greater than the window x:y ratio, so add buffer in the y direction and fill completely along x
		win_im_scale = (float)window_width / (float)image_width;
		scale.x = 2.0f/(float)image_width;
		scale.y = scale.x*window_ratio;
		displacement.x = -1.0f;
		displacement.y = 1.0f - (2.0f - scale.y*(float)image_height) / 2.0f;

		win_im_displacement.x = 0;
		win_im_displacement.y = (win_im_scale*image_height - window_height) / 2.0f;
	}
	else
	{
		//In this case, the image x:y ratio is less than the window x:y ratio, so add buffer in the x direction and fill completely along y
		win_im_scale = (float)window_height / (float)image_height;
		scale.y = 2.0f / (float)image_height;
		scale.x = scale.y/ window_ratio;
		displacement.y = 1.0f;
		displacement.x = -1.0f + (2.0f - scale.x*(float)image_width) / 2.0f;

		win_im_displacement.y = 0;
		win_im_displacement.x = (win_im_scale*image_width - window_width) / 2.0f;
	}

	//x_displacement = 0;
	//y_displacement = 0.5;

	//viewport is (-1,1) in the top left and (1,-1) in the bottom right
	//XMMATRIX ortho_matrix = XMMatrixOrthographicRH(image_width, image_height, FLT_MIN, FLT_MAX);
	XMMATRIX scale_matrix = XMMatrixScaling(scale.x, -scale.y, 1.0f);
	XMMATRIX translate_matrix = XMMatrixTranslation(displacement.x, displacement.y, 0.0f);
	matrices_for_D3D.image_to_viewport = XMMatrixMultiply(scale_matrix, translate_matrix);
	matrices_for_D3D.viewport_to_image = XMMatrixInverse(nullptr,matrices_for_D3D.image_to_viewport);

	scale_matrix = XMMatrixScaling(win_im_scale, win_im_scale, 1.0f);
	translate_matrix = XMMatrixTranslation(win_im_displacement.x, win_im_displacement.y, 0.0f);
	matrices_for_D3D.image_to_window = XMMatrixMultiply(scale_matrix, translate_matrix);
	matrices_for_D3D.window_to_image = XMMatrixInverse(nullptr, matrices_for_D3D.image_to_window);

	matrices_for_HLSL.image_to_viewport = XMMatrixTranspose(matrices_for_D3D.image_to_viewport);
	matrices_for_HLSL.viewport_to_image = XMMatrixTranspose(matrices_for_D3D.viewport_to_image);
	matrices_for_HLSL.image_to_window = XMMatrixTranspose(matrices_for_D3D.image_to_window);
	matrices_for_HLSL.window_to_image = XMMatrixTranspose(matrices_for_D3D.window_to_image);

	update_matrices_flag = true;
	return true;
}
