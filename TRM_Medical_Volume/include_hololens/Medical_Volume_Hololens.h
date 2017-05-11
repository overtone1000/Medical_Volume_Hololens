#pragma once
#include "Medical_Volume.h"
#include "MarchingCubes.h"
#include "Mesh.h"
#include "ProjectIncludes.h"
#include <ppltasks.h> //For asynchronous tasks
#include "ShaderSet.h"
#include "ShaderSet_Hololens.h"
#include "TextureFileOperations.h"
#include "MV_UI.h"

/*
To incorporate this class in a sample Hololens project:
1. Add a reference to the main header:
std::unique_ptr<Medical_Volume_Hololens> m_med_vol;

2. Initialize the instance in the Main class initialization function and load the data file
m_med_vol = std::make_unique<Medical_Volume_Hololens>();
m_med_vol->Initialize(m_deviceResources->GetD3DDevice(), m_deviceResources->GetD3DDeviceContext(), "consolidated.vol", m_deviceResources->GetDeviceSupportsVprt());

3. In the Update function in the Main class, call the medical volume update function. This needs to be after the coordinate system and pointer state are updated.
Don't put this in the Tick function. It's probably too frequent.
m_med_vol->Update(m_deviceResources->GetD3DDevice(), currentCoordinateSystem, holographicFrame, pointerState);

4. In the Render function in the Main class, call the render function:
m_med_vol->Render(m_deviceResources->GetD3DDeviceContext());

5. In the OnDeviceLost function in the main class, release resources:
m_med_vol->ReleaseResources();

6. In the OnDeviceRestored function in the main class, initialize resources:
std::string texturefilename = "consolidated.vol";
m_med_vol->Initialize(m_deviceResources->GetD3DDevice(), m_deviceResources->GetD3DDeviceContext(), texturefilename, m_deviceResources->GetDeviceSupportsVprt());

7. Make sure the consolidated.vol file is packaged
-Put the MedicalData folder containing the file right into the project folder
-Include the file in the project
-Mark it as content and to be included in its properties
-If the file isn't visible, rebuild the project. It should be placed into the output.

8. Change PorjectIncludes.h to point to the headers for the current project to avoid conflicts

9. Make sure all the required shaders are included and properly configured (Shader Model 5, correct entry point "main", shader type).
This will throw a "File Not Found" error in the output if incorrect.
*/

using namespace Windows::Foundation::Numerics;
using namespace Windows::Perception::Spatial;
using namespace Windows::UI::Input::Spatial;
using namespace Windows::Graphics::Holographic;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace Windows::Foundation::Numerics;
using namespace WindowsHolographicCodeSamples;

class Medical_Volume_Hololens :	public Medical_Volume
{
public:
	Medical_Volume_Hololens();
	~Medical_Volume_Hololens();
	void Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, std::string textureFilename, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator);
	
protected:
	void CreateStaticBuffers(ID3D11Device* device);

public:
	void Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	void Update(ID3D11Device* device, HolographicFrame^ holographicFrame, SpatialInteractionSourceState^ pointerState);
	

	void ReleaseResources();
	SpatialCoordinateSystem^ GetCoordinateSystem();

	MV_UI::MeshDisplayMode GetMeshDisplayMode();
	
	void SetPosition(DirectX::XMFLOAT3 position, long long time); 
	void SetMeshDisplayMode(MV_UI::MeshDisplayMode new_mode);
	void SetOrientation(DirectX::XMFLOAT3 new_position, Anatomic_Orientation orientation, Windows::Perception::People::HeadPose^ head, long long currenttime);
	//void ReorientSlice(long long currenttime);
	//void ReorientSlice(long long currenttime, Windows::Perception::People::HeadPose^ head);

	void SetDefaultWindows();
	void SetWindows(float Center, float Width);
	void SetOverlay(bool show_overlay);
	void OverlayThresholdDelta(float delta);
	void StartMarchingCubesTest();
	void StartRayCastingTest1();
	void StartRayCastingTest2();
	
protected:
	void MarchingCubesTest(ID3D11Device* device);
	void RayCastingTest1(ID3D11Device* device);
	void RayCastingTest2(ID3D11Device* device);

	MarchingCubes marchcubes;
	bool render_mc = false;
	bool render_fancy_mc = true;

	bool render_raycast = false;

	TRM_utils::stopwatch pausecase;
	bool pausing = false;
	std::vector<MarchingCubeCases::FullCase> checkedcases;
	bool marchingcubestest = false;
	bool marchingcubestest_initialized = false;
	bool raycastingtest1 = false;
	bool raycastingtest_initialized1 = false;
	bool raycastingtest2 = false;
	bool raycastingtest_initialized2 = false;
	float meshrenderingtest_corners[8];

	bool context_initialized = false;
public:
	void RunMC();
	void RunMC(float isosurface_value);
	void StopMC();

	void SetRaycastDisplay(bool display_raycasting);
private:
	bool updateMC = false;

public:
	void SetSliceDisplay(bool showslice);

private:
	bool showslice = true;
	MV_UI::MeshDisplayMode meshdisplaymode= MV_UI::MeshDisplayMode::Solid;

	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);
	
	MV_UI* user_interface;
	
	Windows::Perception::Spatial::SpatialStationaryFrameOfReference^ m_referenceFrame;
	
	ViewProjectionConstantBuffer viewProjectionConstantBufferData; //this needs to be updated every frame
	ID3D11Buffer* m_viewProjectionConstantBuffer;

	bool update_color_buffer = true;
	ID3D11Buffer* m_PS_colorbuffer;

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct timebufferdata
	{
		unsigned int current_millis;
		unsigned int timeconstant1;
		unsigned int timeconstant2;
		unsigned int timeconstant3;
	};
	timebufferdata tbd;
	ID3D11Buffer* m_timebuffer;
	static_assert((sizeof(timebufferdata) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct OverlayData
	{
		XMFLOAT4 color=XMFLOAT4(0.66, 0.39, 0.72, 1.0);
		float threshold=-200;
		bool overlayenabled=false;
		bool padding1[3];
		float padding2[2];
	};
	static_assert((sizeof(OverlayData) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");

	OverlayData old;
	ID3D11Buffer* m_overlaybuffer;

#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct TransformData
	{
		XMMATRIX textureToModelspace;
		XMMATRIX textureToModelspace_normal;
		XMMATRIX modelToTexturespace;
		XMMATRIX modelToTexturespace_normal;
		unsigned int model_dimensions[4];
	};
	ID3D11Buffer* m_modeltransformbuffer;
	static_assert((sizeof(TransformData) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");

	ID3D11BlendState* g_pBlendState;

	bool UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	
	D3D11_VIEWPORT m_d3dViewport;
	
	ShaderSet_Hololens t_shader_hl;
	ShaderSet_Hololens c_shader_hl;
	ShaderSet_Hololens mc_shader_hl;
	ShaderSet_Hololens mc_shader_fancy_hl;
	ShaderSet_Hololens raycast_shader_hl;
	
	std::string GetVolumeFileName(); //temporary function
};

