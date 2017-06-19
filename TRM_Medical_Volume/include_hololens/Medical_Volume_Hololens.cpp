#include "pch.h"
#include "Medical_Volume_Hololens.h"



const std::string study_of_interest = "consolidated_CTfaceLeah_v03";
//const std::string study_of_interest = "consolidated_CTApartial_v01";

Medical_Volume_Hololens::Medical_Volume_Hololens()
{
	user_interface = new MV_UI(this);
}

Medical_Volume_Hololens::~Medical_Volume_Hololens()
{
	delete user_interface;
}

/*
Medical_Volume_Hololens::~Medical_Volume_Hololens()
{
	ReleaseResources();
	Medical_Volume::~Medical_Volume();
}
*/

void Medical_Volume_Hololens::Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext, std::string textureFilename, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator)
{
	//There's no reason for this to be a function in the dedicated Medical_Volume_Hololens class.
	//This could be done more simply with a thread in the Medical_Volume class.
	TRM_utils::debug("Initializing Medical_Volume_Hololens");
	m_loadingComplete = false;
	Concurrency::create_task([this, device, deviceContext, textureFilename, devicesupportsVPRT, locator]()
	{
		sampler = CreateSamplerState(device);

		std::string filename_str = GetVolumeFileName();
		const char* filename = filename_str.c_str();
		TRM_utils::debug("Loading texture.");
		LoadTexture(device, deviceContext, filename);
		TRM_utils::debug("Texture loaded.");
		//Coordinate system needs to be inverted for DirectX
		float ratio = 0.001f;//Coordinate system for hololens is in m but is in mm for DICOM
		democursorsize = 20 * ratio;
		TRM_utils::debug("Configuring transforms.");
		ConfigureTransforms(ratio, false); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

		TRM_utils::debug("Updating buffers.");
		UpdateSliceBuffers(device, Slice_Orientation::XY);
		UpdateCubeBuffers(device);
		UpdateAxesBuffers(device, 100 * ratio);
		Update3DcursorBuffers(device, Modelspace_VolumeCenter(), 20 * ratio);
		UpdateSliceRimBuffers(device);
		
		UpdateRayCastingVertexBuffers(device);
		t3D->update_maxmin_level_count(t3D->rc.MaxMinLevelCount());

		TRM_utils::debug("Building orientation pairs.");
		BuildOrientationPairs();

		TRM_utils::debug("Initializing shaders");
		InitializeShaders(device, devicesupportsVPRT);

		//Position transform
		//TRM_utils::debug("Size of one XMFLOAT4 is " + TRM_utils::tostring(sizeof(XMFLOAT4X4)));
		//TRM_utils::debug("Size of transform buffer is " + TRM_utils::tostring(sizeof(transforms)));
		const CD3D11_BUFFER_DESC constantBufferDesc_position(sizeof(dtransforms), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(device->CreateBuffer(&constantBufferDesc_position, nullptr, &m_worldtransformbuffer));


		TRM_utils::debug("Medical Volume initialized.");

		// Create the projection buffer, if needed.

		// Create a constant buffer to store view and projection matrices for the camera.
		const CD3D11_BUFFER_DESC constantBufferDesc_projection(sizeof(viewProjectionConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(
			device->CreateBuffer(
				&constantBufferDesc_projection,
				nullptr,
				&m_viewProjectionConstantBuffer
			)
		);

		// Create a constant buffer to set the mesh color
		const CD3D11_BUFFER_DESC constantBufferDesc_meshcolorbuffer(sizeof(old.color), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(
			device->CreateBuffer(
				&constantBufferDesc_meshcolorbuffer,
				nullptr,
				&m_PS_colorbuffer
			)
		);

		// Create a time buffer
		tbd.timeconstant1 = 20000; //Twenty seconds
		const CD3D11_BUFFER_DESC constantBufferDesc_timebuffer(sizeof(timebufferdata), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(
			device->CreateBuffer(
				&constantBufferDesc_timebuffer,
				nullptr,
				&m_timebuffer
			)
		);

		//Create overlaybuffer
		const CD3D11_BUFFER_DESC constantBufferDesc_overlaybuffer(sizeof(OverlayData), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(
			device->CreateBuffer(
				&constantBufferDesc_overlaybuffer,
				nullptr,
				&m_overlaybuffer
			)
		);		

		//Create positions buffer
		const CD3D11_BUFFER_DESC constantBufferDesc_positionsbuffer(sizeof(positionsdata), D3D11_BIND_CONSTANT_BUFFER);
		DX::ThrowIfFailed(
			device->CreateBuffer(
				&constantBufferDesc_positionsbuffer,
				nullptr,
				&m_positions
			)
		);

		CreateStaticBuffers(device);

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
		
		m_referenceFrame = locator->CreateStationaryFrameOfReferenceAtCurrentLocation(); //For reference later...

		Transform_Transition::TransformState initialstate;
		initialstate.time = 0;
		initialstate.transform.position = XMFLOAT3(0, 0, 2);
		initialstate.transform.orientation.forward = XMFLOAT3(0, 0, 1);
		initialstate.transform.orientation.up = XMFLOAT3(0, 1, 0);
		initialstate.transform.camera.forward = XMFLOAT3(0, 0, 1);
		initialstate.transform.camera.up = XMFLOAT3(0, 1, 0);

		transitioner.Initialize(initialstate);

		//meshdisplaymode = MeshDisplayMode::Solid;
		//SetDisplayMode(DisplayMode::FloatingSlice);
		//slice_orientation = Anatomic_Orientation::Default;

		TRM_utils::debug("Initializing marching cubes dictionary.");
		std::string mc_filename = "MarchingCubeDictionary\\mcdictionary_v04.dat";
		mc_filename = TextureFileOperations::createfilename(Windows::ApplicationModel::Package::Current->InstalledLocation->Path, mc_filename);

		marchcubes.Initialize_mcdict(mc_filename);
		
		std::string kdt_filename = "MedicalData\\" + study_of_interest + ".kdt";
		kdt_filename = TextureFileOperations::createfilename(Windows::ApplicationModel::Package::Current->InstalledLocation->Path, kdt_filename);
		if (!TextureFileOperations::checkread(kdt_filename))
		{
			TRM_utils::debug("kdtree file can't be read.");
		}
		else
		{
			TRM_utils::debug("Initializing kdtree.");
			marchcubes.Initialize_kdtree(this, kdt_filename);
		}

		std::string mmt_filename = "MedicalData\\" + study_of_interest + ".mmt";
		mmt_filename = TextureFileOperations::createfilename(Windows::ApplicationModel::Package::Current->InstalledLocation->Path, mmt_filename);
		if (!TextureFileOperations::checkread(mmt_filename))
		{
			TRM_utils::debug("Minmax tree file can't be read.");
		}
		else
		{
			TRM_utils::debug("Loading minmax tree.");
			t3D->rc.LoadRaycastingData_fromfile(mmt_filename);
			t3D->rc.CreateRaycastingBuffers(device);
		}

		TRM_utils::debug("Medical_Volume_Hololens initialization complete.");

		m_loadingComplete = true;
	});
}

void Medical_Volume_Hololens::CreateStaticBuffers(ID3D11Device * device)
{
	if (m_modeltransformbuffer != nullptr)
	{
		m_modeltransformbuffer->Release();
		m_modeltransformbuffer = nullptr;
	}
	//Create model transformbuffer
	CD3D11_BUFFER_DESC constantBufferDesc_transformbuffer;
	constantBufferDesc_transformbuffer.ByteWidth = sizeof(TransformData);
	constantBufferDesc_transformbuffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constantBufferDesc_transformbuffer.Usage = D3D11_USAGE_IMMUTABLE;
	constantBufferDesc_transformbuffer.CPUAccessFlags = 0;// D3D11_CPU_ACCESS_FLAG::D3D11_CPU_ACCESS_WRITE;
	constantBufferDesc_transformbuffer.MiscFlags = 0;
	TransformData td;
	td.textureToModelspace = XMMatrixTranspose(Texturespace_to_Modelspace_Transform);
	td.textureToModelspace_normal = XMMatrixTranspose(Texturespace_to_Modelspace_Transform_Normal);
	td.modelToTexturespace = XMMatrixTranspose(Modelspace_to_Texturespace_Transform);
	td.modelToTexturespace_normal = XMMatrixTranspose(Modelspace_to_Texturespace_Transform_Normal);
	td.model_dimensions[0] = this->GetTexture()->volumedata.width;
	td.model_dimensions[1] = this->GetTexture()->volumedata.height;
	td.model_dimensions[2] = this->GetTexture()->volumedata.depth;
	D3D11_SUBRESOURCE_DATA transformbufferinit;
	transformbufferinit.pSysMem = &td;
	DX::ThrowIfFailed(
		device->CreateBuffer(
			&constantBufferDesc_transformbuffer,
			&transformbufferinit,
			&m_modeltransformbuffer
		)
	);
}

void Medical_Volume_Hololens::SetPosition(DirectX::XMFLOAT3 position, long long time)
{
	TRM_utils::debug("Setting position.");
	Medical_Volume::SetPosition(position, time, 10000000); //unit of time is 100 ns, so thiis is a 1 s transition
}

void Medical_Volume_Hololens::SetOrientation(DirectX::XMFLOAT3 new_position, Anatomic_Orientation orientation, Windows::Perception::People::HeadPose^ head, long long currenttime)
{
	TRM_utils::debug("Setting DisplayMode");
	if (orientation == Anatomic_Orientation::Default || orientation == Anatomic_Orientation::Side || orientation == Anatomic_Orientation::Bottom)
	{
		SetDisplayMode(DisplayMode::OrientationSlice);
	}
	else
	{
		SetDisplayMode(DisplayMode::FloatingSlice);
	}

	slice_orientation = orientation;

	TRM_utils::debug("Setting orientation.");
	float3 f = head->ForwardDirection;
	DirectX::XMFLOAT3 cam_forward = DirectX::XMFLOAT3(f.x, f.y, f.z);
	float3 u = head->UpDirection;
	DirectX::XMFLOAT3 cam_up = DirectX::XMFLOAT3(u.x, u.y, u.z);

	Transform_Transition::View orientation_view = GetOrientationView(orientation);
	TRM_utils::debug("Provided forward orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.forward));
	TRM_utils::debug("Provided up orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.up));

	Transform_Transition::TransformParameters transform;
	transform.position = new_position;
	transform.camera.forward = cam_forward;
	transform.camera.up = cam_up;
	transform.orientation.forward = orientation_view.forward;
	transform.orientation.up = orientation_view.up;
	Medical_Volume::SetTransform(transform, currenttime, 10000000);
	//Medical_Volume::SetTransform(transform, currenttime, 0); //for debugging
}

/*
void Medical_Volume_Hololens::ReorientSlice(long long currenttime)
{
	Transform_Transition::View camview;
	camview.forward = XMFLOAT3(0,0,1);
	camview.up = XMFLOAT3(0,1,0);
	OrientSliceTowardCamera(currenttime, camview);
}


void Medical_Volume_Hololens::ReorientSlice(long long currenttime, Windows::Perception::People::HeadPose ^ head)
{
	Transform_Transition::View camview;
	camview.forward= XMFLOAT3(head->ForwardDirection.x, head->ForwardDirection.y, head->ForwardDirection.z);
	camview.up= XMFLOAT3(head->UpDirection.x, head->UpDirection.y, head->UpDirection.z);
	OrientSliceTowardCamera(currenttime,camview);
}
*/
void Medical_Volume_Hololens::SetDefaultWindows()
{
	t3D->default_windows();
}

void Medical_Volume_Hololens::SetWindows(float Center, float Width)
{
	t3D->update_windows(Center, Width);
}

void Medical_Volume_Hololens::SetOverlay(bool show_overlay)
{
	old.overlayenabled = show_overlay;
}

void Medical_Volume_Hololens::OverlayThresholdDelta(float delta)
{
	old.threshold += delta;
	t3D->update_isosurface_value(old.threshold);
	TRM_utils::debug("Current threshold is " + TRM_utils::tostring(old.threshold));
}

void Medical_Volume_Hololens::StartMarchingCubesTest()
{
	checkedcases.clear();
	pausecase.stop();
	pausecase.reset();

	marchingcubestest_initialized = false;
	for (int n = 0; n < 8; n++)
	{
		meshrenderingtest_corners[n] = 0;
	}
	t3D->volumedata.data = meshrenderingtest_corners;
	t3D->volumedata.column_direction = XMFLOAT3(1, 0, 0);
	t3D->volumedata.row_direction = XMFLOAT3(0, 1, 0);
	t3D->volumedata.depth_direction = XMFLOAT3(0, 0, 1);
	t3D->volumedata.width = 2;
	t3D->volumedata.height = 2;
	t3D->volumedata.depth = 2;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
	t3D->volumedata.voxeldimensions = XMFLOAT3(200, 200, 200);
	t3D->volumedata.DefinePitches();

	marchingcubestest = true;
}

void Medical_Volume_Hololens::StartRayCastingTest1()
{

	TRM_utils::debug("Starting raycasting test.");
	checkedcases.clear();
	pausecase.stop();
	pausecase.reset();

	raycastingtest_initialized1 = false;
	for (int n = 0; n < 8; n++)
	{
		meshrenderingtest_corners[n] = 0;
	}
	t3D->volumedata.data = meshrenderingtest_corners;
	t3D->volumedata.column_direction = XMFLOAT3(1, 0, 0);
	t3D->volumedata.row_direction = XMFLOAT3(0, 1, 0);
	t3D->volumedata.depth_direction = XMFLOAT3(0, 0, 1);
	t3D->volumedata.width = 2;
	t3D->volumedata.height = 2;
	t3D->volumedata.depth = 2;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
	t3D->volumedata.voxeldimensions = XMFLOAT3(100, 200, 50);
	t3D->volumedata.DefinePitches();

	

	pausecase.start();
	raycastingtest1 = true;
}

void Medical_Volume_Hololens::StartRayCastingTest2()
{
	TRM_utils::debug("Starting raycasting test2.");
	checkedcases.clear();
	pausecase.stop();
	pausecase.reset();

	raycastingtest2 = false;
	render_raycast = false;
	raycastingtest_initialized2 = false;

	const unsigned int size = 8;
	const unsigned int size3 = size*size*size;

	//float meshrenderingtest2_corners[3*3*3];
	float meshrenderingtest2_corners[size3];
	for (int n = 0; n < size3; n++)
	{
		meshrenderingtest2_corners[n] = 0;
	}

	//Center ball
	//meshrenderingtest2_corners[13] = 3.0;

	//Corners	
	/*
	meshrenderingtest2_corners[0] = 1.0;
	meshrenderingtest2_corners[2] = 1.0;
	meshrenderingtest2_corners[6] = 1.0;
	meshrenderingtest2_corners[8] = 1.0;
	meshrenderingtest2_corners[18] = 1.0;
	meshrenderingtest2_corners[20] = 1.0;
	meshrenderingtest2_corners[24] = 1.0;
	meshrenderingtest2_corners[26] = 1.0;
	*/

	for (int n = 0; n < size; n++)
	{
		meshrenderingtest2_corners[n + n*size + n*size*size] = 1.0;
		meshrenderingtest2_corners[n + (size - 1 - n)*size + n*size*size] = 1.0;
		meshrenderingtest2_corners[n + n*size + (size - 1 - n)*size*size] = 1.0;
		meshrenderingtest2_corners[n + (size - 1 - n)*size + (size - 1 - n)*size*size] = 1.0;

		meshrenderingtest2_corners[(size - 1 - n) + n*size + n*size*size] = 1.0;
		meshrenderingtest2_corners[(size - 1 - n) + (size-1-n)*size + n*size*size] = 1.0;
		meshrenderingtest2_corners[(size - 1 - n) + n*size + (size - 1 -n)*size*size] = 1.0;
		meshrenderingtest2_corners[(size - 1 - n) + (size - 1 - n)*size + (size - 1 - n)*size*size] = 1.0;
	}

	//Side curve
	//This makes it look like the problem is that the normals don't necessarily point away from the higher value
	//meshrenderingtest2_corners[9] = 3.0;

	//Two solid walls
	/*
	for (int n = 9; n <= 17; n++)
	{
		meshrenderingtest2_corners[n] = 3.0;
	}
	*/
		
	t3D->volumedata.data = meshrenderingtest2_corners;
	t3D->volumedata.column_direction = XMFLOAT3(1, 0, 0);
	t3D->volumedata.row_direction = XMFLOAT3(0, 1, 0);
	t3D->volumedata.depth_direction = XMFLOAT3(0, 0, 1);
	t3D->volumedata.width = size;
	t3D->volumedata.height = size;
	t3D->volumedata.depth = size;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
	t3D->volumedata.voxeldimensions = XMFLOAT3(100, 200, 50);
	t3D->volumedata.DefinePitches();

	t3D->CreateTexture();
	t3D->rc.BuildRaycastingData(&(t3D->volumedata));

	TRM_utils::debug("Raycasting test2 initialization finished.");
	
	raycastingtest2 = true;
}

void Medical_Volume_Hololens::MarchingCubesTest(ID3D11Device* device)
{
	if (!m_loadingComplete) { return; }
	if (marchingcubestest)
	{
		if (!marchingcubestest_initialized)
		{
			t3D->CreateTexture();
			//Coordinate system needs to be inverted for DirectX
			float ratio = 0.001f;//Coordinate system for hololens is in m but is in mm for DICOM
			democursorsize = 20 * ratio;
			//TRM_utils::debug("Configuring transforms.");
			//ConfigureTransforms(ratio, false); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

			//TRM_utils::debug("Building orientation pairs.");
			//BuildOrientationPairs();

			//TRM_utils::debug("Updating buffers.");
			//UpdateSliceBuffers(device, Slice_Orientation::XY);
			//UpdateCubeBuffers(device);
			//UpdateAxesBuffers(device, 100 * ratio);

			//UpdateSliceRimBuffers(device);

			marchingcubestest_initialized = true;
		}

		if (pausecase.elapsed() > 10000)
		{
			pausing = false;
		}
		if (!marchcubes.StillBuilding() && !pausing)
		{
			meshrenderingtest_corners[0] += 0.1;
			std::string deb = "";
			XMFLOAT3 cursorpositions[8];
			XMFLOAT4 cursorcolors[8];
			for (int n = 0; n < 8; n++)
			{
				if (meshrenderingtest_corners[n] >= 0.9)
				{
					meshrenderingtest_corners[n] = 0.1;
					if (n < 7)
					{
						meshrenderingtest_corners[n + 1] += 0.1;
					}
					else
					{
						for (int m = 0; m < 8; m++)
						{
							meshrenderingtest_corners[m] = 0;
						}
					}
				}
				std::string thisn = TRM_utils::tostring(meshrenderingtest_corners[n]);
				while (thisn.length() < 3) { thisn += " "; }
				deb += thisn + ",";

				XMFLOAT3 position = XMFLOAT3(0.25, 0.25, 0.25);
				int temp = n;
				if (temp > 3)
				{
					position.z = 0.75;
					temp -= 4;
				}
				if (temp > 1)
				{
					position.y = 0.75;
					temp -= 2;
				}
				if (temp > 0)
				{
					position.x = 0.75;
				}
				cursorpositions[n] = this->Texturespace_to_Modelspace(position);
				if (meshrenderingtest_corners[n] > 0.5) {
					cursorcolors[n] = XMFLOAT4(1, 1, 1, 1);
				}
				else
				{
					cursorcolors[n] = XMFLOAT4(1, 0, 0, 1);
				}
			}
			Update3DcursorBuffers(device, 8, cursorpositions, cursorcolors, 0.05);


			TRM_utils::debug(deb);
			t3D->volumedata.data = meshrenderingtest_corners;
			t3D->CreateTexture();
			render_mc = true;
			old.threshold = 0.5;
			MarchingCubeCases::FullCase result = marchcubes.Build_bruteforce(device, this, old.threshold);

			//TRM_utils::debug("Doing checked cases pause stuff");
			bool casealreadychecked = false;
			for (auto it = checkedcases.begin(); it != checkedcases.end(); it++)
			{
				if (result == *it)
				{
					casealreadychecked = true;
					break;
				}
			}
			if (!casealreadychecked)
			{
				pausing = true;
				pausecase.reset();
				pausecase.start();
				checkedcases.push_back(result);
			}
		}
	}
}

void Medical_Volume_Hololens::RayCastingTest1(ID3D11Device * device)
{
	if (!m_loadingComplete) { return; }
	if (raycastingtest1)
	{
		if (!raycastingtest_initialized1)
		{
			t3D->CreateTexture();

			//Coordinate system needs to be inverted for DirectX
			float ratio = 0.001f;//Coordinate system for hololens is in m but is in mm for DICOM
			democursorsize = 20 * ratio;
			TRM_utils::debug("Configuring transforms.");
			ConfigureTransforms(ratio, false); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

			CreateStaticBuffers(device); //This has to be done after transforms are configured

			t3D->update_isosurface_value(0.5);

			TRM_utils::debug("Building orientation pairs.");
			BuildOrientationPairs();

			TRM_utils::debug("Updating buffers.");
			//UpdateSliceBuffers(device, Slice_Orientation::XY);
			UpdateCubeBuffers(device);
			UpdateAxesBuffers(device, 100 * ratio);

			//UpdateSliceRimBuffers(device);

			UpdateRayCastingVertexBuffers(device);
			t3D->update_maxmin_level_count(t3D->rc.MaxMinLevelCount());

			raycastingtest_initialized1 = true;
		}

		if (pausecase.elapsed() > 10)
		{
			TRM_utils::debug("Updating raycast test texture.");
			meshrenderingtest_corners[0] += 0.1;
			std::string deb = "";
			XMFLOAT3 cursorpositions[8];
			XMFLOAT4 cursorcolors[8];
			for (int n = 0; n < 8; n++)
			{
				if (meshrenderingtest_corners[n] >= 0.9)
				{
					meshrenderingtest_corners[n] = 0.1;
					if (n < 7)
					{
						meshrenderingtest_corners[n + 1] += 0.1;
					}
					else
					{
						for (int m = 0; m < 8; m++)
						{
							meshrenderingtest_corners[m] = 0;
						}
					}
				}
				std::string thisn = TRM_utils::tostring(meshrenderingtest_corners[n]);
				while (thisn.length() < 3) { thisn += " "; }
				deb += thisn + ",";

				XMFLOAT3 position = XMFLOAT3(0.25, 0.25, 0.25);
				int temp = n;
				if (temp > 3)
				{
					position.z = 0.75;
					temp -= 4;
				}
				if (temp > 1)
				{
					position.y = 0.75;
					temp -= 2;
				}
				if (temp > 0)
				{
					position.x = 0.75;
				}
				cursorpositions[n] = this->Texturespace_to_Modelspace(position);
				if (meshrenderingtest_corners[n] > 0.5) {
					cursorcolors[n] = XMFLOAT4(1, 1, 1, 1);
				}
				else
				{
					cursorcolors[n] = XMFLOAT4(1, 0, 0, 1);
				}
			}
			Update3DcursorBuffers(device, 8, cursorpositions, cursorcolors, 0.05);

			TRM_utils::debug(deb);
			t3D->CreateTexture();
			t3D->update_isosurface_value(0.5);
			render_raycast = true;
		}
	}
}

void Medical_Volume_Hololens::RayCastingTest2(ID3D11Device * device)
{

	if (!m_loadingComplete) { return; }
	if (raycastingtest2)
	{
		if (!raycastingtest_initialized2)
		{
			render_raycast = false;

			//t3D->CreateTexture();

			//Coordinate system needs to be inverted for DirectX
			float ratio = 0.001f;//Coordinate system for hololens is in m but is in mm for DICOM
			democursorsize = 20 * ratio;
			TRM_utils::debug("Configuring transforms.");
			ConfigureTransforms(ratio, false); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

			CreateStaticBuffers(device); //This has to be done after transforms are configured
			
			TRM_utils::debug("Building orientation pairs.");
			BuildOrientationPairs();

			TRM_utils::debug("Updating buffers.");
			//UpdateSliceBuffers(device, Slice_Orientation::XY);
			UpdateCubeBuffers(device);
			UpdateAxesBuffers(device, 100 * ratio);

			//UpdateSliceRimBuffers(device);

			t3D->update_isosurface_value(0.5);

			t3D->rc.CreateRaycastingBuffers(device);
			UpdateRayCastingVertexBuffers(device);
			t3D->update_maxmin_level_count(t3D->rc.MaxMinLevelCount());

			raycastingtest_initialized2 = true;
			render_raycast = true;
		}		
	}
}

void Medical_Volume_Hololens::RunMC()
{
	updateMC = true;
	render_mc = true;
}

void Medical_Volume_Hololens::RunMC(float isosurface_value)
{
	old.threshold = isosurface_value;
	RunMC();
}

void Medical_Volume_Hololens::StopMC()
{
	render_mc = false;
}

void Medical_Volume_Hololens::SetRaycastDisplay(bool display_raycasting)
{
	render_raycast = display_raycasting;
}

void Medical_Volume_Hololens::SetSliceDisplay(bool showslice)
{
	this->showslice = showslice;
}

bool Medical_Volume_Hololens::UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose)
{
	// Loading is asynchronous. Resources must be created before they can be updated.
	// Cameras can also be added asynchronously, in which case they must be initialized
	// before they can be used.
	if (!m_loadingComplete)
	{
		return false;
	}

	m_d3dViewport = CD3D11_VIEWPORT(
		cameraPose->Viewport.Left,
		cameraPose->Viewport.Top,
		cameraPose->Viewport.Width,
		cameraPose->Viewport.Height
	);

	// The projection transform for each frame is provided by the HolographicCameraPose.
	HolographicStereoTransform cameraProjectionTransform = cameraPose->ProjectionTransform;

	// Get a container object with the view and projection matrices for the given
	// pose in the given coordinate system.
	Platform::IBox<HolographicStereoTransform>^ viewTransformContainer = cameraPose->TryGetViewTransform(m_referenceFrame->CoordinateSystem); //Use the static coordinate system so the object stays put

	// If TryGetViewTransform returns a null pointer, that means the pose and coordinate
	// system cannot be understood relative to one another; content cannot be rendered
	// in this coordinate system for the duration of the current frame.
	// This usually means that positional tracking is not active for the current frame, in
	// which case it is possible to use a SpatialLocatorAttachedFrameOfReference to render
	// content that is not world-locked instead.

	/*
	XMfloat4   cameraPositions[2];
	XMFLOAT4  lightPosition;
	XMFLOAT4X4 viewProjection[2];
	*/

	bool viewTransformAcquired = viewTransformContainer != nullptr;
	if (viewTransformAcquired)
	{
		// Otherwise, the set of view transforms can be retrieved.
		HolographicStereoTransform viewCoordinateSystemTransform = viewTransformContainer->Value;

		// Update the view matrices. Holographic cameras (such as Microsoft HoloLens) are
		// constantly moving relative to the world. The view matrices need to be updated
		// every frame.
		XMStoreFloat4x4(
			&viewProjectionConstantBufferData.viewProjection[0],
			XMMatrixTranspose(XMLoadFloat4x4(&viewCoordinateSystemTransform.Left) * XMLoadFloat4x4(&cameraProjectionTransform.Left))
		);
		XMStoreFloat4x4(
			&viewProjectionConstantBufferData.viewProjection[1],
			XMMatrixTranspose(XMLoadFloat4x4(&viewCoordinateSystemTransform.Right) * XMLoadFloat4x4(&cameraProjectionTransform.Right))
		);

		float4x4 viewInverse;
		bool left_invertible = Windows::Foundation::Numerics::invert(viewCoordinateSystemTransform.Left, &viewInverse);
		if (left_invertible)
		{
			// For the purposes of this sample, use the camera position as a light source.
			float4 cameraPosition = float4(viewInverse.m41, viewInverse.m42, viewInverse.m43, 0.f);
			float4 lightPosition = cameraPosition + float4(0.f, 0.25f, 0.f, 0.f);

			//cameraPosition = float4(0, 0, 0, 0);
			//lightPosition = float4(0, 0, 0, 0);
			//TRM_utils::debug("Camera Position = " + TRM_utils::tostring(cameraPosition.x) + "," + TRM_utils::tostring(cameraPosition.y) + "," + TRM_utils::tostring(cameraPosition.z));
			XMStoreFloat4(&viewProjectionConstantBufferData.cameraPositions[0], DirectX::XMLoadFloat4(&cameraPosition));
			XMStoreFloat4(&viewProjectionConstantBufferData.lightPosition, DirectX::XMLoadFloat4(&lightPosition));
		}
		bool right_invertible = Windows::Foundation::Numerics::invert(viewCoordinateSystemTransform.Right, &viewInverse);
		if (right_invertible)
		{
			// For the purposes of this sample, use the camera position as a light source.
			float4 cameraPosition = float4(viewInverse.m41, viewInverse.m42, viewInverse.m43, 0.f);
			float4 lightPosition = cameraPosition + float4(0.f, 0.25f, 0.f, 0.f);

			//cameraPosition = float4(0, 0, 0, 0);
			//lightPosition = float4(0, 0, 0, 0);
			//TRM_utils::debug("Camera Position = " + TRM_utils::tostring(cameraPosition.x) + "," + TRM_utils::tostring(cameraPosition.y) + "," + TRM_utils::tostring(cameraPosition.z));
			XMStoreFloat4(&viewProjectionConstantBufferData.cameraPositions[1], DirectX::XMLoadFloat4(&cameraPosition));
		}
	}

	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr && m_viewProjectionConstantBuffer != nullptr && viewTransformAcquired) {
		// Update the view and projection matrices.
		deviceContext->UpdateSubresource(
			m_viewProjectionConstantBuffer,
			0,
			nullptr,
			&viewProjectionConstantBufferData,
			0,
			0
		);
	}

	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr && m_PS_colorbuffer != nullptr && update_color_buffer) {
		//Update the mesh color buffer
		deviceContext->UpdateSubresource(
			m_PS_colorbuffer,
			0,
			nullptr,
			&old.color,
			0,
			0
		);
		update_color_buffer = false;
	}
	

	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr && m_timebuffer != nullptr) {
		// Update the current time
		tbd.current_millis = TRM_utils::millis();
		// Update the time buffer
		deviceContext->UpdateSubresource(
			m_timebuffer,
			0,
			nullptr,
			&tbd,
			0,
			0
		);
	}

	// Loading is asynchronous. Resources must be created before they can be updated.
	if (deviceContext != nullptr && m_overlaybuffer != nullptr) {
		//Update the data
		deviceContext->UpdateSubresource(
			m_overlaybuffer,
			0,
			nullptr,
			&old,
			0,
			0
		);
	}

	// Loading is asynchronous. Resources must be created before they can be updated.

	if (deviceContext != nullptr && m_positions != nullptr && update_positions) {
		positionsdata positions;
		positions.modelcenter = this->Modelspace_VolumeCenter();
		TRM_utils::debug("Position buffer updated to "
			+ TRM_utils::tostring(positions.modelcenter.x) + ","
			+ TRM_utils::tostring(positions.modelcenter.y) + ","
			+ TRM_utils::tostring(positions.modelcenter.z));
		deviceContext->UpdateSubresource(
			m_positions,
			0,
			nullptr,
			&positions,
			0,
			0
		);
		update_positions = false;
	}


	//Load the current position_transform into the buffer
	if (update_transform_buffer)
	{
		//TRM_utils::debug("Updating transform buffer.");
		deviceContext->UpdateSubresource(m_worldtransformbuffer, 0, nullptr, &dtransforms, 0, 0);
		update_transform_buffer = false;
	}

	return true;
}

void Medical_Volume_Hololens::Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose)
{
	// Loading is asynchronous. Resources must be created before drawing can occur.
	if (!m_loadingComplete)
	{
		return;
		TRM_utils::debug("Loading isn't complete.");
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

	//TRM_utils::debug("New Position = " + TRM_utils::tostring(position.x) + "," + TRM_utils::tostring(position.y) + "," + TRM_utils::tostring(position.z));
	//Load window buffers
	t_shader_hl.PushToContext(deviceContext);
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, &m_d3dViewport);
	
	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, &m_worldtransformbuffer);
	deviceContext->VSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);

	deviceContext->PSSetConstantBuffers(0, 1, &m_worldtransformbuffer);
	deviceContext->PSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);
	deviceContext->PSSetConstantBuffers(2, 1, t3D->get_windowbuffer_pp());

	deviceContext->PSSetShaderResources(0, 1, t3D->get_textureview_pp());
	deviceContext->PSSetSamplers(0, 1, &sampler);

	if (showslice) { 
		deviceContext->PSSetConstantBuffers(3, 1, &m_overlaybuffer);
		mesh_slice.Render(deviceContext, 2); 
	}

	//deviceContext->PSSetSamplers(0, 1, nullptr);
	c_shader_hl.PushToContext(deviceContext);
	if (showslice) { mesh_slicerim.Render(deviceContext, 2); }
	mesh_cube.Render(deviceContext, 2);
	//mesh_3Dcursor.Render(deviceContext, 2);
	//mesh_axes.Render(deviceContext, 2);
	//TRM_utils::debug("Rendering complete.");	

	if (render_mc)
	{
		deviceContext->PSSetConstantBuffers(3, 1, &m_PS_colorbuffer);
		//TRM_utils::debug("Rendering marching cubes result.");
		mc_shader_hl.PushToContext(deviceContext);
		marchcubes.Render(deviceContext, 2);
		if (render_fancy_mc)
		{
			mc_shader_fancy_hl.PushToContext(deviceContext);
			deviceContext->VSSetConstantBuffers(4, 1, &m_timebuffer);
			deviceContext->VSSetConstantBuffers(5, 1, &m_positions);
			marchcubes.RenderFancy(deviceContext, 2);
		}
		//TRM_utils::debug("Done rendering marching cubes result.");
	}

	if (render_raycast && t3D->rc.ResourceviewsReady())
	{
		//TRM_utils::debug("Rendering raycasting.");
		deviceContext->VSSetConstantBuffers(2, 1, &m_modeltransformbuffer);
		deviceContext->PSSetConstantBuffers(0, 1, &m_worldtransformbuffer);
		deviceContext->PSSetConstantBuffers(1, 1, &m_viewProjectionConstantBuffer);
		deviceContext->PSSetConstantBuffers(4, 1, &m_modeltransformbuffer);

		raycast_shader_hl.PushToContext(deviceContext);
		deviceContext->PSSetShaderResources(1, 1, t3D->rc.get_addresses_view_pp());
		deviceContext->PSSetShaderResources(2, 1, t3D->rc.get_volume_minmax_view_pp());
		deviceContext->PSSetShaderResources(3, 1, t3D->rc.get_skips_view_pp());
		mesh_raycast.Render(deviceContext, 2);
	}
}

void Medical_Volume_Hololens::Update(ID3D11Device* device, HolographicFrame^ holographicFrame, SpatialInteractionSourceState^ pointerState)
{
	if (!m_loadingComplete)
	{
		return;
	}

	auto poses = holographicFrame->CurrentPrediction->CameraPoses;
	for (int n = 0; n < (int)poses->Size; n++)
	{
		auto cameraPose = poses->GetAt(n);

		HolographicCameraRenderingParameters^ renderingParameters = holographicFrame->GetRenderingParameters(cameraPose);

		float3 focuspoint;
		XMFLOAT3 focuspointXM = DXMathHelper::xmfloat3_component_add(Modelspace_VolumeCenter(), GetNextPosition());
		focuspoint.x = focuspointXM.x;
		focuspoint.y = focuspointXM.y;
		focuspoint.z = focuspointXM.z;
		//TRM_utils::debug("Focus point: " + TRM_utils::tostring(focuspoint.x) + "," + TRM_utils::tostring(focuspoint.y) + "," + TRM_utils::tostring(focuspoint.z));

		if (m_referenceFrame != nullptr)
		{
			renderingParameters->SetFocusPoint(m_referenceFrame->CoordinateSystem, focuspoint);
		}
	}

	user_interface->Update(holographicFrame, m_referenceFrame->CoordinateSystem, pointerState);

	SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(m_referenceFrame->CoordinateSystem, holographicFrame->CurrentPrediction->Timestamp);
	Transform_Transition::View camview;
	if (spp != nullptr)
	{
		camview.forward = XMFLOAT3(spp->Head->ForwardDirection.x, spp->Head->ForwardDirection.y, spp->Head->ForwardDirection.z);
		//camview.forward = XMFLOAT3(spp->Head->Position.x, spp->Head->Position.y, spp->Head->Position.z);
		//camview.forward = DXMathHelper::xmfloat3_component_subtract(Realspace_VolumeCenter(),camview.forward);
		camview.up = XMFLOAT3(spp->Head->UpDirection.x, spp->Head->UpDirection.y, spp->Head->UpDirection.z);
	}

	Medical_Volume::Update(device, camview, holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);

	if (updateMC)
	{
		//marchcubes.Build(device, this, old.threshold);
		marchcubes.BuildFancy(device, this, old.threshold,tbd.timeconstant1);

		/*
		std::vector<unsigned long> testindices;
		std::vector<VertexType_col> testvertices;

		VertexType_col vert;
		vert.color = XMFLOAT4(1, 0, 0, 1);

		vert.position = Texturespace_to_Modelspace(XMFLOAT3(0, 0, 0));
		testvertices.push_back(vert);
		vert.position = Texturespace_to_Modelspace(XMFLOAT3(1, 0, 0));
		testvertices.push_back(vert);
		vert.position = Texturespace_to_Modelspace(XMFLOAT3(1, 1, 1));
		testvertices.push_back(vert);

		testindices.push_back(0);
		testindices.push_back(1);
		testindices.push_back(2);
		testindices.push_back(0);
		testindices.push_back(2);
		testindices.push_back(1);

		mesh_3Dcursor.Clear();
		mesh_3Dcursor.Update(device, testvertices, testindices);
		*/

		updateMC = false;
	}

	if (render_raycast)
	{
		t3D->rc.UpdateRaycastingBuffers(device);
	}

	MarchingCubesTest(device);
	RayCastingTest1(device);
	RayCastingTest2(device);
}

void Medical_Volume_Hololens::ReleaseResources()
{
	this->m_loadingComplete = false;
	Medical_Volume::ReleaseResources();

	// Release camera-specific resources.
	if (m_viewProjectionConstantBuffer) { m_viewProjectionConstantBuffer->Release(); m_viewProjectionConstantBuffer = nullptr; }
	if (m_PS_colorbuffer) { m_PS_colorbuffer->Release(); m_PS_colorbuffer = nullptr; }

	user_interface->Release();
}

SpatialCoordinateSystem ^ Medical_Volume_Hololens::GetCoordinateSystem()
{
	return m_referenceFrame->CoordinateSystem;
}

MV_UI::MeshDisplayMode Medical_Volume_Hololens::GetMeshDisplayMode()
{
	return meshdisplaymode;
}

void Medical_Volume_Hololens::SetMeshDisplayMode(MV_UI::MeshDisplayMode new_mode)
{
	this->meshdisplaymode = new_mode;
}

void Medical_Volume_Hololens::InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT)
{
	// On devices that do support the D3D11_FEATURE_D3D11_OPTIONS3::
	// VPAndRTArrayIndexFromAnyShaderFeedingRasterizer optional feature
	// we can avoid using a pass-through geometry shader to set the render
	// target array index, thus avoiding any overhead that would be 
	// incurred by setting the geometry shader stage.
	//std::wstring vertexShaderFileName = m_usingVprtShaders ? L"ms-appx:///VprtVertexShader.cso" : L"ms-appx:///VertexShader.cso";

	//Parts of this function should be done in the Medical_Volume_Hololens class
	//This is because file access on Windows UWP is so different
	std::wstring vertexShaderFileName_texture = devicesupportsVPRT ? L"ms-appx:///Texture_VprtVertexShader.cso" : L"ms-appx:///Texture_VertexShader.cso";
	std::wstring pixelShaderFileName_texture = L"ms-appx:///Texture_ps_monochromatic.cso";
	std::wstring geometryShaderFileName_texture = L"ms-appx:///Texture_GeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC textureinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::texture_input_description()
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

	std::wstring vertexShaderFileName_mesh = devicesupportsVPRT ? L"ms-appx:///Mesh_VPRTVertexShader.cso" : L"ms-appx:///Mesh_VertexShader.cso";
	std::wstring pixelShaderFileName_mesh = L"ms-appx:///Mesh_PixelShader.cso";
	std::wstring geometryShaderFileName_mesh = L"ms-appx:///Mesh_GeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC meshinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::normal_input_description(),
		//Medical_Texture3D::color_input_description()
	};
	mc_shader_hl.InitializeAsynchronously(device, meshinputelements, ARRAYSIZE(meshinputelements), vertexShaderFileName_mesh, geometryShaderFileName_mesh, pixelShaderFileName_mesh, devicesupportsVPRT);
	
	std::wstring vertexShaderFileName_fancymesh = devicesupportsVPRT ? L"ms-appx:///Mesh_VPRTVertexShader_FancyBuild.cso" : L"ms-appx:///Mesh_VertexShader_FancyBuild.cso";
	std::wstring pixelShaderFileName_fancymesh = L"ms-appx:///Mesh_PixelShader_FancyBuild.cso";
	std::wstring geometryShaderFileName_fancymesh = L"ms-appx:///Mesh_GeometryShader_FancyBuild.cso";
	static const D3D11_INPUT_ELEMENT_DESC fancymeshinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::normal_input_description(),
		Medical_Texture3D::texture_input_description(),
		Medical_Texture3D::uinteger_input_description()
	};
	mc_shader_fancy_hl.InitializeAsynchronously(device, fancymeshinputelements, ARRAYSIZE(fancymeshinputelements), vertexShaderFileName_fancymesh, geometryShaderFileName_fancymesh, pixelShaderFileName_fancymesh, devicesupportsVPRT);

	std::wstring vertexShaderFileName_raycast= devicesupportsVPRT ? L"ms-appx:///RayCast_VPRTVertexShader.cso" : L"ms-appx:///RayCast_VertexShader.cso";
	std::wstring pixelShaderFileName_raycast = L"ms-appx:///RayCast_PixelShader.cso";
	std::wstring geometryShaderFileName_raycast = L"ms-appx:///RayCast_GeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC raycastinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::uinteger_input_description()
	};
	raycast_shader_hl.InitializeAsynchronously(device, raycastinputelements, ARRAYSIZE(raycastinputelements), vertexShaderFileName_raycast, geometryShaderFileName_raycast, pixelShaderFileName_raycast, devicesupportsVPRT);


}

std::string Medical_Volume_Hololens::GetVolumeFileName()
{
	std::string starting_filename = "MedicalData\\" + study_of_interest + ".vol";
	//std::string starting_filename = "MedicalData\\consolidated_CT03.vol";
	std::string fileName_str;
	//This works for read and write, and files can be uploaded to this folder through the emulator,
	//but for some reason ONLY IF THERE'S ALREADY A FILE THERE
	//string fileName_str = TextureFileOperations::createfilename(Windows::Storage::ApplicationData::Current->LocalFolder->Path, "dummy.txt");

	//This works. Just have to put it in the project folder, set it as Content, and give the same relative path listed under the file's properties.
	fileName_str = TextureFileOperations::createfilename(Windows::ApplicationModel::Package::Current->InstalledLocation->Path, starting_filename);
	//TextureFileOperations::checkwrite(fileName_str);
	TextureFileOperations::checkread(fileName_str);

	return fileName_str;
}
