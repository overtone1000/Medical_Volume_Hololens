#pragma once
#include "Medical_Volume.h"
#include "HolographicSpaceCalculations.h"
#include "MarchingCubes.h"
#include "Mesh.h"
#include "ProjectIncludes.h"
#include <ppltasks.h> //For asynchronous tasks
#include "ShaderSet.h"
#include "ShaderSet_Hololens.h"
#include "TextureFileOperations.h"
#include <ViewProjection.h>
#include "UserInputInterface.h"
#include "TreeMenu.h"

/*
To incorporate this class in a sample Hololens project:
1. Add a reference in the Main class header:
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

9. Make sure all the required shaders are included and properly configured (Shader RegularGrid 5, correct entry point "main", shader type).
This will throw a "File Not Found" error in the output if incorrect.
*/

using namespace Windows::Foundation::Numerics;
using namespace Windows::Perception::Spatial;
using namespace Windows::UI::Input::Spatial;
using namespace Windows::Graphics::Holographic;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace WindowsHolographicCodeSamples;

class Medical_Volume_Hololens :	public Medical_Volume, public ButtonHandler, public UserInputInterface
{
protected:
	static const float Hololens_DICOM_ratio;
	HolographicFrame^ holographicFrame;
	SpatialCoordinateSystem^ coordinateSystem;

public:
	Medical_Volume_Hololens();
	~Medical_Volume_Hololens();
	void Initialize(ID3D11Device* device, std::string textureFilename, bool devicesupportsVPRT, ViewProjection* view_projection);
	void InitializeAsynchronously(ID3D11Device* device, std::string textureFilename, bool devicesupportsVPRT, ViewProjection* view_projection);
	
public:
	void Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	void Update(ID3D11Device* device, HolographicFrame^ newholographicFrame, SpatialCoordinateSystem^ newcoordinateSystem, SpatialInteractionSourceState^ pointerState, PerspectiveTransform* pt, long long currenttime);
	
	void ReleaseResources();
	SpatialCoordinateSystem^ GetCoordinateSystem();

	void SetOrientation(DirectX::XMFLOAT3 new_position, Anatomic_Orientation orientation, Windows::Perception::People::HeadPose^ head, long long currenttime);
	//void ReorientSlice(long long currenttime);
	//void ReorientSlice(long long currenttime, Windows::Perception::People::HeadPose^ current_head_view);

	void SetDefaultWindows();
	void SetWindows(float Center, float Width);
	void DeltaWindows(float Center_delta, float Width_delta);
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

	ViewProjection* view_projection;

public:
	void RunMC();
	void RunMC(float isosurface_value);
	void StopMC();

	void SetRaycastDisplay(bool display_raycasting);
	enum RaycastingType
	{
		Isosurface,
		MIP,
		Summation
	};
	void SetRaycastType(RaycastingType newtype);
	RaycastingType GetRaycastType();
private:
	bool updateMC = false;
	RaycastingType rc_type=RaycastingType::MIP;
public:
	bool GetSliceDisplay();
	void SetSliceDisplay(bool showslice);

private:
	bool showslice = true;
	

	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);
	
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

	ID3D11BlendState* g_pBlendState;

	bool UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	
	ShaderSet_Hololens t_shader_hl;
	ShaderSet_Hololens cline_shader_hl;
	ShaderSet_Hololens mc_shader_hl;
	ShaderSet_Hololens mc_shader_fancy_hl;
	ShaderSet_Hololens raycast_isosurface_shader_hl;
	ShaderSet_Hololens raycast_summation_shader_hl;
	ShaderSet_Hololens raycast_MIP_shader_hl;
	
	std::string GetVolumeFileName(); //temporary function

public:
	void Button_Move_Action(long long currenttime);
	void Button_Windowing_Action(long long currenttime);
	void Button_Scaling_Action(long long currenttime);

	MedicalVolumeMenu menu;
	void AttachToHead();
	void ReleaseFromHead();
	void SetDistanceFromHead(float distance);
	bool IsAttachedToHead();
	float DistanceFromHead();
private:
	enum InteractionMode
	{
		SlicePosition,
		Moving,
		Windowing,
		Scaling,
		Threshold,
		Rotation
	};
	InteractionMode imode = InteractionMode::Windowing;
	
	bool attached_to_head = false;
	float distance_from_head = 0.5f;

	float position_coefficient = 1.0f;
	float threshold_coefficient = 200.0f;
	float windowing_coefficient = 100.0f;

	//UserInputInterface virtual functions
public:
	void Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args);

	void SourceDetected(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourcePressed(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceReleased(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceLost(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);

	void NavigationStarted(SpatialGestureRecognizer^ sender, SpatialNavigationStartedEventArgs^ args);
	void NavigationUpdated(SpatialGestureRecognizer^ sender, SpatialNavigationUpdatedEventArgs^ args);
	void NavigationCompleted(SpatialGestureRecognizer^ sender, SpatialNavigationCompletedEventArgs^ args);
	void NavigationCanceled(SpatialGestureRecognizer^ sender, SpatialNavigationCanceledEventArgs^ args);
};