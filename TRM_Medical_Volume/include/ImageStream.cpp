#include "pch.h"
#include "ImageStream.h"

ImageStream::ImageStream():
	mesh_image(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK),
	mesh_frame(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, D3D11_CULL_BACK)
{
}

ImageStream::~ImageStream()
{
	ReleaseResources();
}

void ImageStream::InitializeAsynchronously(ID3D11Device * device, ID3D11DeviceContext * deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator ^ locator, ViewProjection* view_projection)
{
	if (initialization_thread.joinable())
	{
		initialization_thread.join();
	}
	
	initialization_thread = std::thread(&ImageStream::Initialize,this,device,deviceContext, devicesupportsVPRT,locator, view_projection); //This is how a non-static member function of an instance must be called
}

void ImageStream::Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator, ViewProjection* view_projection)
{
	initialized = false;
	context_initialized = false;

	ReleaseResources();

	this->view_projection = view_projection;

	TRM_utils::debug("Initializing Image Stream");

	sampler = CreateSamplerState(device);

	TRM_utils::debug("Initializing shaders");
	InitializeShaders(device, devicesupportsVPRT);
	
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
	DX::ThrowIfFailed(device->CreateBlendState(&BlendState, &g_pBlendState));

	Transform_Transition::TransformState initialstate;
	initialstate.time = 0;
	initialstate.transform.position = XMFLOAT3(0, 0, 2);
	initialstate.transform.orientation.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.orientation.up = XMFLOAT3(0, 1, 0);
	initialstate.transform.camera.forward = XMFLOAT3(0, 0, 1);
	initialstate.transform.camera.up = XMFLOAT3(0, 1, 0);

	TRM_utils::debug("Creating dummy image.");
	SetImageParameters(device, 50, 50, 0.5f);
	
	StartTCPListener();

	TRM_utils::debug("Image Stream initialization complete.");

	initialized = true;
}

void ImageStream::Render(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	// Loading is asynchronous. Resources must be created before drawing can occur.
	if (!initialized)
	{
		return;
		TRM_utils::debug("ImageStream initialization isn't complete.");
	}

	if (!UpdateBuffers(deviceContext, cameraPose))
	{
		return;
	}

	if (!context_initialized)
	{
		float bf[4] = { 0, 0, 0, 0 };
		UINT sampleMask = 0xffffffff;
		deviceContext->OMSetBlendState(g_pBlendState, bf, sampleMask);
		context_initialized = true;
	}

	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, view_projection->Viewport());

	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(1, 1, view_projection->ViewProjectionBuffer());

	deviceContext->PSSetConstantBuffers(0, 1, ModelWorldTransformBuffer());
	deviceContext->PSSetConstantBuffers(1, 1, view_projection->ViewProjectionBuffer());
	
	deviceContext->PSSetShaderResources(0, 1, &srv);
	deviceContext->PSSetSamplers(0, 1, &sampler);

	c_shader_hl.PushToContext(deviceContext);
	mesh_frame.Render(deviceContext, 2);

	t_shader_hl.PushToContext(deviceContext);
	mesh_image.Render(deviceContext, 2);
}

void ImageStream::Update(ID3D11Device * device, HolographicFrame ^ holographicFrame, SpatialInteractionSourceState ^ pointerState)
{
	UpdateModelTransform(holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);

	// Create the shader resource view for the texture.
	HRESULT res = device->CreateShaderResourceView(tex, &srvDesc, &srv);
	if (res != S_OK)
	{
		TRM_utils::debug("Error: Problem with texture 2D resource view creation");
	}
}

void ImageStream::SetImageParameters(ID3D11Device* device, int columns, int rows, float width)
{
	image_params_initialized = false;

	float height = width / columns*rows;
	
	//Frame mesh
	std::vector<unsigned long> frame_indices;
	std::vector<VertexType_col> frame_vertices;

	VertexType_col frame_vert;
	frame_vert.color = XMFLOAT4(1, 1, 1, 1);
	frame_vert.position = XMFLOAT3(0, 0, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(width, 0, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(0, height, 0);
	frame_vertices.push_back(frame_vert);
	frame_vert.position = XMFLOAT3(width, height, 0);
	frame_vertices.push_back(frame_vert);

	frame_indices.push_back(0);
	frame_indices.push_back(1);
	frame_indices.push_back(1);
	frame_indices.push_back(3);
	frame_indices.push_back(3);
	frame_indices.push_back(2);
	frame_indices.push_back(2);
	frame_indices.push_back(0);

	mesh_frame.Clear();
	mesh_frame.Update(device, frame_vertices, frame_indices);

	//Image mesh
	std::vector<unsigned long> image_indices;
	std::vector<VertexType_tex> image_vertices;

	VertexType_tex image_vert;
	image_vert.texture = XMFLOAT2(0, 1);
	image_vert.position = XMFLOAT3(0,0,0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(1, 1);
	image_vert.position = XMFLOAT3(width, 0,0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(0, 0);
	image_vert.position = XMFLOAT3(0, height,0);
	image_vertices.push_back(image_vert);
	image_vert.texture = XMFLOAT2(1, 0);
	image_vert.position = XMFLOAT3(width, height, 0);
	image_vertices.push_back(image_vert);

	image_indices.push_back(0);
	image_indices.push_back(2);
	image_indices.push_back(1);
	image_indices.push_back(1);
	image_indices.push_back(2);
	image_indices.push_back(3);

	mesh_image.Clear();
	mesh_image.Update(device, image_vertices, image_indices);

	//Create Texture2D (dynamic buffer)
	
	pDesc.Width = columns;
	pDesc.Height = rows;
	pDesc.MipLevels = 1;
	pDesc.Format = DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT;
	pDesc.Usage = D3D11_USAGE_DYNAMIC;
	pDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	pDesc.MiscFlags = 0; //was 0 in old program
	pDesc.ArraySize = 1;
	pDesc.SampleDesc.Count = 1;
	pDesc.SampleDesc.Quality = 0;
	
	//Initialize image data
	imagedata.clear();
	imagedata.resize(columns * rows);
	for (int n = 0; n < columns/2; n++)
	{
		for (int m = 0; m < rows/2; m++)
		{
			imagedata[m * columns + n] = XMFLOAT3(1.0, 0.0, 0.0); //red in the top left
		}
		for (int m = rows / 2 + 1; m < rows; m++)
		{
			imagedata[m * columns + n] = XMFLOAT3(0.0, 1.0, 0.0); //green in the bottom left
		}
	}

	for (int n = columns/2+1; n < columns; n++)
	{
		for (int m = 0; m < rows; m++)
		{
			imagedata[m * columns + n] = XMFLOAT3(0.0, 0.0, 1.0); //blue on the right
		}
	}

	/*
	D3D11_SUBRESOURCE_DATA pInitialData;
	pInitialData.SysMemPitch = sizeof(float)*columns;
	pInitialData.SysMemSlicePitch = sizeof(float)*rows*columns;
	pInitialData.pSysMem = imagedata.data();
	*/
	if (tex)
	{
		tex->Release();
		tex = nullptr;
	}
	HRESULT res = device->CreateTexture2D(&pDesc, nullptr, &tex);
	if (res != S_OK)
	{
		TRM_utils::debug("Error: Problem with texture 2D creation");
	}

	// Setup the shader resource view description.
	
	srvDesc.Format = pDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture3D.MostDetailedMip = 0;
	srvDesc.Texture3D.MipLevels = -1;

	// Create the shader resource view for the texture.
	TRM_utils::debug("Creating Texture2D resource view");
	res = device->CreateShaderResourceView(tex, &srvDesc, &srv);
	if (res != S_OK)
	{
		TRM_utils::debug("Error: Problem with texture 2D resource view creation");
	}

	//Initialize the image transform
	RegularGridSpatialParameters sp;
	sp.modelspace_is_righthanded = true;
	sp.texturespace_is_righthanded = true;
	sp.model_directions[0] = XMFLOAT3(1, 0, 0);
	sp.model_directions[1] = XMFLOAT3(0, 1, 0);
	sp.model_directions[2] = XMFLOAT3(0, 0, 1);
	sp.model_origin = XMFLOAT3(0, 0, 0);
	sp.model_voxelcounts[0] = columns;
	sp.model_voxelcounts[1] = rows;
	sp.model_voxelcounts[2] = 1;
	sp.model_voxeldimensions = XMFLOAT3(width/(float)columns, height/(float)rows, 0);
	sp.scale_ratio = 1.0;
	RegularGrid_SpatialModel::InitializeSpatialModel(device, sp);
	
	image_params_initialized = true;
}

void ImageStream::UpdateTexture(ID3D11DeviceContext* deviceContext)
{
	if (deviceContext != nullptr && tex != nullptr) {
		D3D11_MAPPED_SUBRESOURCE mapped;
		deviceContext->Map(tex,0,D3D11_MAP_WRITE_DISCARD,0,&mapped);

		mapped.RowPitch = sizeof(imagedata[0])*pDesc.Width;
		mapped.DepthPitch = sizeof(imagedata[0])*pDesc.Height*pDesc.Width;
		memcpy(mapped.pData, imagedata.data(), imagedata.size() * sizeof(imagedata[0]));

		deviceContext->Unmap(tex, 0);
	}
}

bool ImageStream::UpdateBuffers(ID3D11DeviceContext * deviceContext, HolographicCameraPose ^ cameraPose)
{
	if (!UpdateSpatialBuffer(deviceContext))
	{
		return false;
	}

	UpdateTexture(deviceContext);

	return true;
}

void ImageStream::InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT)
{
	// On devices that do support the D3D11_FEATURE_D3D11_OPTIONS3::
	// VPAndRTArrayIndexFromAnyShaderFeedingRasterizer optional feature
	// we can avoid using a pass-through geometry shader to set the render
	// target array index, thus avoiding any overhead that would be 
	// incurred by setting the geometry shader stage.
	//std::wstring vertexShaderFileName = m_usingVprtShaders ? L"ms-appx:///VprtVertexShader.cso" : L"ms-appx:///VertexShader.cso";

	//New shaders and textureinputelements are needed here...
	std::wstring vertexShaderFileName_texture = devicesupportsVPRT ? L"ms-appx:///ImageStream_VPRTVertexShader.cso" : L"ms-appx:///ImageStream_VertexShader.cso";
	std::wstring pixelShaderFileName_texture = L"ms-appx:///ImageStream_PixelShader.cso";
	std::wstring geometryShaderFileName_texture = L"ms-appx:///ImageStream_GeometryShader.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC texture_input_description;
	texture_input_description.SemanticName = "TEXCOORD";
	texture_input_description.SemanticIndex = 0;
	texture_input_description.Format = DXGI_FORMAT_R32G32_FLOAT;
	texture_input_description.InputSlot = 0;
	texture_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	texture_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	texture_input_description.InstanceDataStepRate = 0;

	static const D3D11_INPUT_ELEMENT_DESC textureinputelements[] =
	{
		vertex_input_description,
		texture_input_description
	};

	t_shader_hl.InitializeAsynchronously(device, textureinputelements, ARRAYSIZE(textureinputelements), vertexShaderFileName_texture, geometryShaderFileName_texture, pixelShaderFileName_texture, devicesupportsVPRT);

	std::wstring vertexShaderFileName_color = devicesupportsVPRT ? L"ms-appx:///VPRTVertexShader.cso" : L"ms-appx:///VertexShader.cso";
	std::wstring pixelShaderFileName_color = L"ms-appx:///PixelShader.cso";
	std::wstring geometryShaderFileName_color = L"ms-appx:///GeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC colorinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::color_input_description()
	};
	c_shader_hl.InitializeAsynchronously(device, colorinputelements, ARRAYSIZE(colorinputelements), vertexShaderFileName_color, geometryShaderFileName_color, pixelShaderFileName_color, devicesupportsVPRT);
}

ID3D11SamplerState * ImageStream::GetSamplerState(ID3D11Device * dev)
{
	return sampler;
}

ID3D11SamplerState * ImageStream::CreateSamplerState(ID3D11Device * dev)
{
	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER::D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_BORDER;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_MODE::D3D11_TEXTURE_ADDRESS_CLAMP;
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

void ImageStream::ReleaseResources()
{
	RegularGrid_SpatialModel::ReleaseResources();
}

void ImageStream::SetOrientation(DirectX::XMFLOAT3 new_position, Windows::Perception::People::HeadPose ^ head, long long currenttime)
{
	TRM_utils::debug("Setting orientation.");
	float3 f = head->ForwardDirection;
	DirectX::XMFLOAT3 cam_forward = DirectX::XMFLOAT3(f.x, f.y, f.z);
	float3 u = head->UpDirection;
	DirectX::XMFLOAT3 cam_up = DirectX::XMFLOAT3(u.x, u.y, u.z);

	Transform_Transition::View orientation_view;
	orientation_view.forward = XMFLOAT3(0, 0, -1); //This needs to be negative so that the correct side of the texture faces the opposite direction of the camera.
	orientation_view.up = XMFLOAT3(0, 1, 0);
	TRM_utils::debug("Provided forward orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.forward));
	TRM_utils::debug("Provided up orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.up));

	Transform_Transition::TransformParameters transform;
	transform.position = new_position;
	transform.camera.forward = cam_forward;
	transform.camera.up = cam_up;
	transform.orientation.forward = orientation_view.forward;
	transform.orientation.up = orientation_view.up;
	SetTransform(transform, currenttime, 10000000);
}

void ImageStream::StartTCPListener()
{
	continue_tcp_listening = false;
	if (tcp_listener_thread.joinable())
	{
		tcp_listener_thread.join();
	}

	WSADATA wsaData;

	int iResult;

	// Initialize Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		TRM_utils::debug("WSAStartup failed: %d\n" + TRM_utils::tostring(iResult));
		return;
	}

#define DEFAULT_PORT "27015"

	struct addrinfo *result = NULL, *ptr = NULL, hints;

	ZeroMemory(&hints, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;
	hints.ai_flags = AI_PASSIVE;

	// Resolve the local address and port to be used by the server
	iResult = getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
	if (iResult != 0) {
		TRM_utils::debug("getaddrinfo failed: %d\n" + TRM_utils::tostring(iResult));
		WSACleanup();
		return;
	}

	SOCKET ListenSocket = INVALID_SOCKET;

	// Create a SOCKET for the server to listen for client connections
	ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);

	if (ListenSocket == INVALID_SOCKET) {
		TRM_utils::debug("Error at socket(): %ld\n" + TRM_utils::tostring(WSAGetLastError()));
		freeaddrinfo(result);
		WSACleanup();
		return;
	}

	// Setup the TCP listening socket
	iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);
	if (iResult == SOCKET_ERROR) {
		TRM_utils::debug("bind failed with error: %d\n" + TRM_utils::tostring(WSAGetLastError()));
		freeaddrinfo(result);
		closesocket(ListenSocket);
		WSACleanup();
		return;
	}

	freeaddrinfo(result);

	continue_tcp_listening = true;
	
	tcp_listener_thread = std::thread(&ImageStream::LoopTCPListener, this, ListenSocket); //This is how a non-static member function of an instance must be called
}

void ImageStream::LoopTCPListener(SOCKET ListenSocket)
{
	TRM_utils::debug("Starting TCP loop.");
	while (continue_tcp_listening)
	{
		if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR) {
			TRM_utils::debug("Listen failed with error: %ld\n" + TRM_utils::tostring(WSAGetLastError()));
			closesocket(ListenSocket);
			WSACleanup();
			return;
		}

		if (ListenSocket != NULL)
		{
			SOCKET ClientSocket;

			ClientSocket = INVALID_SOCKET;

			// Accept a client socket
			ClientSocket = accept(ListenSocket, NULL, NULL);
			if (ClientSocket == INVALID_SOCKET) {
				TRM_utils::debug("accept failed: %d\n" + TRM_utils::tostring(WSAGetLastError()));
				closesocket(ListenSocket);
				WSACleanup();
				return;
			}
			else
			{
				//Successfully gets here with telnet. Spawn another thread to handle traffic?
				TRM_utils::debug("Client socket is " + TRM_utils::tostring(ClientSocket));

				bool keep_connection = true;

#define DEFAULT_BUFLEN 512

				char recvbuf[DEFAULT_BUFLEN];
				int iResult, iSendResult;
				int recvbuflen = DEFAULT_BUFLEN;

				// Receive until the peer shuts down the connection
				while(keep_connection)
				{

					iResult = recv(ClientSocket, recvbuf, recvbuflen, 0);
					if (iResult > 0) {
						TRM_utils::debug("Bytes received: %d\n" + TRM_utils::tostring(iResult));

						// Echo the buffer back to the sender
						iSendResult = send(ClientSocket, recvbuf, iResult, 0);
						if (iSendResult == SOCKET_ERROR) {
							TRM_utils::debug("send failed: %d\n" + TRM_utils::tostring(WSAGetLastError()));
							closesocket(ClientSocket);
							WSACleanup();
							return;
						}
						TRM_utils::debug("Bytes sent: %d\n" + TRM_utils::tostring(iSendResult));
					}
					else if (iResult == 0)
						//This really does only happen when telnet closes the connection.
						keep_connection = false;
					else {
						TRM_utils::debug("recv failed: %d\n" + TRM_utils::tostring(WSAGetLastError()));
						closesocket(ClientSocket);
						WSACleanup();
						return;
					}

				}
			}
		}
	}
}

