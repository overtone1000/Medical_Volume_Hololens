#include "pch.h"
#include "Medical_Volume_Hololens.h"

const float Medical_Volume_Hololens::Hololens_DICOM_ratio = 0.001f; //Coordinate system for hololens is in m but is in mm for DICOM

//const std::string study_of_interest = "consolidated_CTfaceLeah_v04";
const std::string study_of_interest = "consolidated_synthetic_pyramid_v03";
//const std::string study_of_interest = "consolidated_synthetic_v02";

Medical_Volume_Hololens::Medical_Volume_Hololens()
{
}

Medical_Volume_Hololens::~Medical_Volume_Hololens()
{
}

void Medical_Volume_Hololens::Initialize(ID3D11Device * device, std::string textureFilename, bool devicesupportsVPRT, ViewProjection * view_projection)
{
	TRM_utils::debug("Initializing Medical_Volume_Hololens");
	m_loadingComplete = false;
	this->view_projection = view_projection;

	sampler = CreateSamplerState(device);

	std::string filename_str = GetVolumeFileName();
	const char* filename = filename_str.c_str();
	TRM_utils::debug("Loading texture.");
	if (LoadTexture(device, filename))
	{
		TRM_utils::debug("Texture loaded.");
	}
	else
	{
		TRM_utils::debug("Error loading texture.");
	}
	//Coordinate system needs to be inverted for DirectX

	democursorsize = 20 * Hololens_DICOM_ratio;

	Medical_Volume::InitializeSpatialModel(device, Hololens_DICOM_ratio, true); //Hololens examples do use a right-handed coordinate system

	TRM_utils::debug("Updating buffers.");
	UpdateSliceBuffers(device, Slice_Orientation::XY);
	UpdateCubeBuffers(device);
	UpdateAxesBuffers(device, 100 * Hololens_DICOM_ratio);
	Update3DcursorBuffers(device, model->GetObjectCenter(), 20 * Hololens_DICOM_ratio);
	UpdateSliceRimBuffers(device);

	UpdateRayCastingVertexBuffers(device);
	t3D->update_maxmin_level_count(raycaster.MaxMinLevelCount());

	TRM_utils::debug("Building orientation pairs.");
	BuildOrientationPairs();

	TRM_utils::debug("Initializing shaders");
	InitializeShaders(device, devicesupportsVPRT);

	TRM_utils::debug("Medical Volume initialized.");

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
		TRM_utils::debug("Loading raycaster without minmax tree."); //This takes a while, so set it to occur on its own thread. The rc will change its flag when the buffers are ready for the render function.
		std::thread t([this, mmt_filename, device]
		{
			raycaster.LoadRaycastingData_empty();
			raycaster.CreateRaycastingBuffers(device);
		});
		t.detach(); //Detach the thread so that it can operate after this function completes. Risks uncaught errors.
	}
	else
	{
		TRM_utils::debug("Loading raycaster with minmax tree."); //This takes a while, so set it to occur on its own thread. The rc will change its flag when the buffers are ready for the render function.
		std::thread t([this,mmt_filename,device] 
		{
			raycaster.LoadRaycastingData_fromfile(mmt_filename);
			raycaster.CreateRaycastingBuffers(device);
		});
		t.detach(); //Detach the thread so that it can operate after this function completes. Risks uncaught errors.
	}


	menu.InitializeVolumeMenu(device, devicesupportsVPRT, view_projection, this->model, this); //(SpatialObject*)

	TRM_utils::debug("Medical_Volume_Hololens initialization complete.");
	
	m_loadingComplete = true;
}

/*
Medical_Volume_Hololens::~Medical_Volume_Hololens()
{
	ReleaseResources();
	Medical_Volume::~Medical_Volume();
}
*/

void Medical_Volume_Hololens::InitializeAsynchronously(ID3D11Device * device, std::string textureFilename, bool devicesupportsVPRT, ViewProjection* view_projection)
{
	//There's no reason for this to be a function in the dedicated Medical_Volume_Hololens class.
	//This could be done more simply with a thread in the Medical_Volume class.
	
	m_loadingComplete = false;
	Concurrency::create_task([this, device, textureFilename, devicesupportsVPRT, view_projection]()
	{
		this->Initialize(device, textureFilename, devicesupportsVPRT, view_projection);
	});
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
	DirectX::XMFLOAT3 head_forward = DirectX::XMFLOAT3(f.x, f.y, f.z);
	float3 u = head->UpDirection;
	DirectX::XMFLOAT3 head_up = DirectX::XMFLOAT3(u.x, u.y, u.z);

	PerspectiveTransform orientation_view = GetOrientationView(orientation);
	TRM_utils::debug("Provided forward orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.GetForward()));
	TRM_utils::debug("Provided up orientation view: " + DXMathHelper::xmfloat3_tostring(orientation_view.GetUp()));

	Transform_Transition::TransformParameters transform;
	transform.position = new_position;
	transform.current_head_view.Set(XMFLOAT3(0, 0, 0), head_forward, head_up);
	transform.inherent_model_rotation = orientation_view;
	model->SetTransform(&transform, currenttime, 10000000);
	//Medical_Volume::SetTransform(transform, currenttime, 0); //for debugging
}

/*
void Medical_Volume_Hololens::ReorientSlice(long long currenttime)
{
	Transform_Transition::View camview;
	camview.forward = XMFLOAT3(0,0,1);
	camview.up = XMFLOAT3(0,1,0);
	OrientSliceTowardHead(currenttime, camview);
}


void Medical_Volume_Hololens::ReorientSlice(long long currenttime, Windows::Perception::People::HeadPose ^ current_head_view)
{
	Transform_Transition::View camview;
	camview.forward= XMFLOAT3(current_head_view->ForwardDirection.x, current_head_view->ForwardDirection.y, current_head_view->ForwardDirection.z);
	camview.up= XMFLOAT3(current_head_view->UpDirection.x, current_head_view->UpDirection.y, current_head_view->UpDirection.z);
	OrientSliceTowardHead(currenttime,camview);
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

void Medical_Volume_Hololens::DeltaWindows(float Center_delta, float Width_delta)
{
	t3D->update_windows_delta(Center_delta, Width_delta);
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
	RegularGridConfiguration* config = new RegularGridConfiguration();
	config->column_direction= XMFLOAT3(1, 0, 0);
	config->row_direction = XMFLOAT3(0, 1, 0);
	config->depth_direction = XMFLOAT3(0, 0, 1);
	config->voxeldimensions = XMFLOAT3(200, 200, 200);
	t3D->volumedata.SetSpatialConfiguration(config);
	t3D->volumedata.width = 2;
	t3D->volumedata.height = 2;
	t3D->volumedata.depth = 2;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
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
	RegularGridConfiguration* config = new RegularGridConfiguration();
	config->column_direction = XMFLOAT3(1, 0, 0);
	config->row_direction = XMFLOAT3(0, 1, 0);
	config->depth_direction = XMFLOAT3(0, 0, 1);
	config->voxeldimensions = XMFLOAT3(100, 200, 50);
	t3D->volumedata.SetSpatialConfiguration(config);
	t3D->volumedata.width = 2;
	t3D->volumedata.height = 2;
	t3D->volumedata.depth = 2;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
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
	RegularGridConfiguration* config = new RegularGridConfiguration();
	config->column_direction = XMFLOAT3(1, 0, 0);
	config->row_direction = XMFLOAT3(0, 1, 0);
	config->depth_direction = XMFLOAT3(0, 0, 1);
	config->voxeldimensions = XMFLOAT3(100, 200, 50);
	t3D->volumedata.SetSpatialConfiguration(config);
	t3D->volumedata.width = size;
	t3D->volumedata.height = size;
	t3D->volumedata.depth = size;
	t3D->volumedata.position = XMFLOAT3(0, 0, 0);
	t3D->volumedata.DefinePitches();

	t3D->CreateTexture();
	raycaster.BuildRaycastingData(&(t3D->volumedata));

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

			democursorsize = 20 * Hololens_DICOM_ratio;
			//TRM_utils::debug("Configuring transforms.");
			//ConfigureTransforms(ratio, false); //DirectX usually uses a left-handed coordinate system, but the hololens does not.

			//TRM_utils::debug("Building inherent_model_rotation pairs.");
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
				cursorpositions[n] = model->Texturespace_to_Modelspace(position);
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
	
			democursorsize = 20 * Hololens_DICOM_ratio;
			TRM_utils::debug("Configuring transforms.");
			
			Medical_Volume::InitializeSpatialModel(device,Hololens_DICOM_ratio,true);

			t3D->update_isosurface_value(0.5);

			TRM_utils::debug("Building orientation pairs.");
			BuildOrientationPairs();

			TRM_utils::debug("Updating buffers.");
			//UpdateSliceBuffers(device, Slice_Orientation::XY);
			UpdateCubeBuffers(device);
			UpdateAxesBuffers(device, 100 * Hololens_DICOM_ratio);

			//UpdateSliceRimBuffers(device);

			UpdateRayCastingVertexBuffers(device);
			t3D->update_maxmin_level_count(raycaster.MaxMinLevelCount());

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
				cursorpositions[n] = model->Texturespace_to_Modelspace(position);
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
			
			democursorsize = 20 * Hololens_DICOM_ratio;
			TRM_utils::debug("Configuring transforms.");
			
			Medical_Volume::InitializeSpatialModel(device, Hololens_DICOM_ratio,true);
			
			TRM_utils::debug("Building orientation pairs.");
			BuildOrientationPairs();

			TRM_utils::debug("Updating buffers.");
			//UpdateSliceBuffers(device, Slice_Orientation::XY);
			UpdateCubeBuffers(device);
			UpdateAxesBuffers(device, 100 * Hololens_DICOM_ratio);

			//UpdateSliceRimBuffers(device);

			t3D->update_isosurface_value(0.5);

			raycaster.CreateRaycastingBuffers(device);
			UpdateRayCastingVertexBuffers(device);
			t3D->update_maxmin_level_count(raycaster.MaxMinLevelCount());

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

void Medical_Volume_Hololens::SetRaycastType(RaycastingType newtype)
{
	rc_type = newtype;
}

Medical_Volume_Hololens::RaycastingType Medical_Volume_Hololens::GetRaycastType()
{
	return rc_type;
}

bool Medical_Volume_Hololens::GetSliceDisplay()
{
	return this->showslice;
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
		positions.modelcenter = model->GetObjectCenter();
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

	model->UpdateSpatialBuffer(deviceContext);

	return true;
}

void Medical_Volume_Hololens::Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose)
{
	if (!RenderingEnabled())
	{
		return;
	}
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

	float bf[4] = { 0, 0, 0, 0 };
	UINT sampleMask = 0xffffffff;
	deviceContext->OMSetBlendState(g_pBlendState, bf, sampleMask);
	if (!context_initialized)
	{
		context_initialized = true;
	}

	//TRM_utils::debug("New Position = " + TRM_utils::tostring(position.x) + "," + TRM_utils::tostring(position.y) + "," + TRM_utils::tostring(position.z));
	//Load window buffers
	t_shader_hl.PushToContext(deviceContext);
	// Set the viewport for this camera.
	deviceContext->RSSetViewports(1, view_projection->Viewport());
	
	// Send the constant buffer to the vertex shader.
	deviceContext->VSSetConstantBuffers(0, 1, model->SpatialObject::ModelWorldTransformBuffer());
	deviceContext->VSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());

	deviceContext->PSSetConstantBuffers(0, 1, model->SpatialObject::ModelWorldTransformBuffer());
	deviceContext->PSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());
	deviceContext->PSSetConstantBuffers(2, 1, t3D->get_windowbuffer_pp());

	deviceContext->PSSetShaderResources(0, 1, t3D->get_textureview_pp());
	deviceContext->PSSetSamplers(0, 1, &sampler);

	if (showslice) { 
		deviceContext->PSSetConstantBuffers(3, 1, &m_overlaybuffer);
		mesh_slice.Render(deviceContext, 2); 
	}

	//deviceContext->PSSetSamplers(0, 1, nullptr);
	cline_shader_hl.PushToContext(deviceContext);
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
		if (render_fancy_mc && marchcubes.StillBuilding())
		{
			mc_shader_fancy_hl.PushToContext(deviceContext);
			deviceContext->VSSetConstantBuffers(4, 1, &m_timebuffer);
			deviceContext->VSSetConstantBuffers(5, 1, &m_positions);
			marchcubes.RenderFancy(deviceContext, 2);
		}
		//TRM_utils::debug("Done rendering marching cubes result.");
	}

	if (render_raycast && raycaster.ResourceviewsReady())
	{
		deviceContext->VSSetConstantBuffers(2, 1, model->ModelTextureTransformBuffer());

		deviceContext->PSSetConstantBuffers(0, 1, model->ModelWorldTransformBuffer());
		deviceContext->PSSetConstantBuffers(1, 1, view_projection->CurrentViewProjectionTransformBuffer());
		deviceContext->PSSetConstantBuffers(4, 1, model->ModelTextureTransformBuffer());

		switch (rc_type)
		{
		case RaycastingType::Isosurface:
			deviceContext->PSSetShaderResources(1, 1, raycaster.get_addresses_view_pp());
			deviceContext->PSSetShaderResources(2, 1, raycaster.get_volume_minmax_view_pp());
			deviceContext->PSSetShaderResources(3, 1, raycaster.get_skips_view_pp());
			raycast_isosurface_shader_hl.PushToContext(deviceContext);
			break;
		case RaycastingType::MIP:
			raycast_MIP_shader_hl.PushToContext(deviceContext);
			break;
		case RaycastingType::Summation:
			raycast_summation_shader_hl.PushToContext(deviceContext);
			break;
		}
		mesh_raycast.Render(deviceContext, 2);
	}

	menu.Render(deviceContext);
}

void Medical_Volume_Hololens::Update(ID3D11Device* device, HolographicFrame^ newholographicFrame, SpatialCoordinateSystem^ newcoordinateSystem, SpatialInteractionSourceState^ pointerState, PerspectiveTransform* pt, long long currenttime)
{
	if (!RenderingEnabled())
	{
		return;
	}
	if (!m_loadingComplete)
	{
		return;
	}

	this->holographicFrame = newholographicFrame;
	this->coordinateSystem = newcoordinateSystem;

	if (attached_to_head)
	{
		Transform_Transition::TransformState current_transform = model->GetCurrentTransform();
		current_transform.time = currenttime;
		current_transform.transform.current_head_view = *pt;
		XMVECTOR difference = XMLoadFloat3(&pt->GetForward());
		difference = XMVector3Normalize(difference);
		difference = XMVectorScale(difference, distance_from_head);
		XMVECTOR head = XMLoadFloat3(&pt->GetOrigin());
		XMVECTOR new_position = XMVectorAdd(head, difference);
		XMFLOAT3 new_position_f3;
		XMStoreFloat3(&new_position_f3, new_position);
		current_transform.transform.position = new_position_f3;
	}

	auto poses = holographicFrame->CurrentPrediction->CameraPoses;
	for (int n = 0; n < (int)poses->Size; n++)
	{
		auto cameraPose = poses->GetAt(n);

		HolographicCameraRenderingParameters^ renderingParameters = holographicFrame->GetRenderingParameters(cameraPose);

		float3 focuspoint;
		XMFLOAT3 focuspointXM = DXMathHelper::xmfloat3_component_add(model->GetObjectCenter(), model->GetNextPosition());
		focuspoint.x = focuspointXM.x;
		focuspoint.y = focuspointXM.y;
		focuspoint.z = focuspointXM.z;
		//TRM_utils::debug("Focus point: " + TRM_utils::tostring(focuspoint.x) + "," + TRM_utils::tostring(focuspoint.y) + "," + TRM_utils::tostring(focuspoint.z));

		if (view_projection->ReferenceFrame() != nullptr)
		{
			renderingParameters->SetFocusPoint(view_projection->ReferenceFrame()->CoordinateSystem, focuspoint);
		}
	}

	Medical_Volume::Update(device, pt, currenttime);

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
		raycaster.UpdateRaycastingBuffers(device);
	}

	MarchingCubesTest(device);
	RayCastingTest1(device);
	RayCastingTest2(device);

	menu.Update(currenttime, pt);
}

void Medical_Volume_Hololens::ReleaseResources()
{
	this->m_loadingComplete = false;
	Medical_Volume::ReleaseResources();


	if (m_PS_colorbuffer) { m_PS_colorbuffer->Release(); m_PS_colorbuffer = nullptr; }
}

SpatialCoordinateSystem ^ Medical_Volume_Hololens::GetCoordinateSystem()
{
	return view_projection->ReferenceFrame()->CoordinateSystem;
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
	std::wstring geometryShaderFileName_color = L"ms-appx:///LineGeometryShader.cso";
	static const D3D11_INPUT_ELEMENT_DESC colorinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::color_input_description()
	};
	cline_shader_hl.InitializeAsynchronously(device, colorinputelements, ARRAYSIZE(colorinputelements), vertexShaderFileName_color, geometryShaderFileName_color, pixelShaderFileName_color, devicesupportsVPRT);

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

	std::wstring vertexShaderFileName_raycast= devicesupportsVPRT ? L"ms-appx:///Raycast_VPRT_vs.cso" : L"ms-appx:///Raycast_vs.cso";
	std::wstring pixelShaderFileName_raycast_isosurface = L"ms-appx:///Raycast_Lin-Iso_ps.cso";
	std::wstring geometryShaderFileName_raycast = L"ms-appx:///Raycast_gs.cso";
	static const D3D11_INPUT_ELEMENT_DESC raycastinputelements[] =
	{
		Medical_Texture3D::vertex_input_description(),
		Medical_Texture3D::uinteger_input_description()
	};
	raycast_isosurface_shader_hl.InitializeAsynchronously(device, raycastinputelements, ARRAYSIZE(raycastinputelements), vertexShaderFileName_raycast, geometryShaderFileName_raycast, pixelShaderFileName_raycast_isosurface, devicesupportsVPRT);

	std::wstring pixelShaderFileName_raycast_MIP = L"ms-appx:///Raycast_Lin-MIP_ps.cso";
	raycast_MIP_shader_hl.InitializeAsynchronously(device, raycastinputelements, ARRAYSIZE(raycastinputelements), vertexShaderFileName_raycast, geometryShaderFileName_raycast, pixelShaderFileName_raycast_MIP, devicesupportsVPRT);

	std::wstring pixelShaderFileName_raycast = L"ms-appx:///RayCast_Lin-Sum_ps.cso";
	raycast_summation_shader_hl.InitializeAsynchronously(device, raycastinputelements, ARRAYSIZE(raycastinputelements), vertexShaderFileName_raycast, geometryShaderFileName_raycast, pixelShaderFileName_raycast, devicesupportsVPRT);

	TRM_utils::debug("Medical volume hololens initialization threads started.");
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

void Medical_Volume_Hololens::Button_Move_Action(long long currenttime)
{
	AttachToHead();
	imode = Moving;
}

void Medical_Volume_Hololens::Button_Windowing_Action(long long currenttime)
{
	imode = Windowing;
}

void Medical_Volume_Hololens::Button_Scaling_Action(long long currenttime)
{
	imode = Scaling;
}

void Medical_Volume_Hololens::AttachToHead()
{
	attached_to_head = true;
}

void Medical_Volume_Hololens::ReleaseFromHead()
{
	attached_to_head = false;
}

void Medical_Volume_Hololens::SetDistanceFromHead(float distance)
{
	distance_from_head = distance;
}

bool Medical_Volume_Hololens::IsAttachedToHead()
{
	return attached_to_head;
}

float Medical_Volume_Hololens::DistanceFromHead()
{
	return distance_from_head;
}

void Medical_Volume_Hololens::Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args)
{
	//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
	SpatialPointerPose^ spp = args->TryGetPointerPose(this->coordinateSystem); //This is preferred. This is the position when the gesture was detected.

	if (args->TapCount == 1)
	{
		//image_stream->EnableRendering();
		//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
		//image_stream->SetOrientation(meters_ahead(spp, 0.5f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
	}
	if (args->TapCount == 2)
	{
		//Double tap is a good place for debug stuff
		//med_vol->DisableRendering();
		//image_stream->SetOrientation(two_meters_aheadax(spp), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);

		//image_stream->DisableRendering();
		//med_vol->EnableRendering();

		float min = GetTexture()->get_minimum_value();
		float max = GetTexture()->get_maximum_value();

		if (GetSliceDisplay())
		{
			//imode = InteractionMode::Windowing;
			SetSliceDisplay(false);
			SetRaycastDisplay(true);
			switch (GetRaycastType())
			{
			case Medical_Volume_Hololens::RaycastingType::MIP:
			{
				SetRaycastType(Medical_Volume_Hololens::RaycastingType::Summation);
				//med_vol->SetWindows(311110.563, 402346.719); //Center = 311110, Width = 402346 is good for current_head_view CT summation raycaster
				float adjust;
				adjust = 0.75f*(float)GetTexture()->volumedata.depth; //assume that the densest thing is only 75% the thickness of the depth for US
				min *= adjust;
				max *= adjust;
				windowing_coefficient = (max - min) / 5.0;
				SetWindows((max + min) / 2.0f, max - min);
				break;
			}
			case Medical_Volume_Hololens::RaycastingType::Summation:
			{
				SetRaycastType(Medical_Volume_Hololens::RaycastingType::MIP);
				//med_vol->SetWindows(1035, 2350); //Center = 1035, Width = 2350 is good for current_head_view CT MIP raycaster
				windowing_coefficient = (max - min) / 5.0;
				SetWindows((max + min) / 2.0f, max - min);
				break;
			}
			default:
				break;
			}
		}
		else
		{
			//imode = InteractionMode::SlicePosition;
			SetSliceDisplay(true);
			SetRaycastDisplay(false);
			windowing_coefficient = (max - min) / 5.0;
			SetWindows((max + min) / 2.0f, max - min);
		}


		SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
		SetOrientation(HolographicSpaceCalculations::meters_ahead(spp, distance_from_head), Anatomic_Orientation::Axial, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
	}
}

void Medical_Volume_Hololens::SourceDetected(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	menu.Show();
}

void Medical_Volume_Hololens::SourcePressed(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
}

void Medical_Volume_Hololens::SourceReleased(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
}

void Medical_Volume_Hololens::SourceLost(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	//menu.Hide();
}

void Medical_Volume_Hololens::NavigationStarted(SpatialGestureRecognizer ^ sender, SpatialNavigationStartedEventArgs ^ args)
{
	last_scroll_value = 0;

	switch (imode)
	{
	case InteractionMode::SlicePosition:
		break;
	case InteractionMode::Threshold:
		break;
	case InteractionMode::Rotation:
		break;
	case InteractionMode::Windowing:
		break;
	default:
		TRM_utils::debug("Undefined interaction mode.");
		break;
	}
}

void Medical_Volume_Hololens::NavigationUpdated(SpatialGestureRecognizer ^ sender, SpatialNavigationUpdatedEventArgs ^ args)
{
	float3 delta = args->NormalizedOffset - last_scroll_value;
	last_scroll_value = args->NormalizedOffset;

	switch (imode)
	{
	case InteractionMode::SlicePosition:
		TexturespaceDistanceDelta(-delta.z*position_coefficient);
		break;
	case InteractionMode::Threshold:
		OverlayThresholdDelta(delta.y*threshold_coefficient);
		break;
	case InteractionMode::Windowing:
		DeltaWindows(delta.x*windowing_coefficient, delta.y*windowing_coefficient);
		break;
	case InteractionMode::Rotation:
		break;
	default:
		TRM_utils::debug("Undefined interaction mode.");
		break;
	}
}

void Medical_Volume_Hololens::NavigationCompleted(SpatialGestureRecognizer ^ sender, SpatialNavigationCompletedEventArgs ^ args)
{
}

void Medical_Volume_Hololens::NavigationCanceled(SpatialGestureRecognizer ^ sender, SpatialNavigationCanceledEventArgs ^ args)
{
}
