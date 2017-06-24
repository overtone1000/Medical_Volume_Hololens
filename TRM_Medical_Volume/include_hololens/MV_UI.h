#pragma once

#include <Collection.h>
#include "TRM_utils.h"
#include "ProjectIncludes.h"
class Medical_Volume_Hololens; //forward declare and then reference the header only in the cpp to avoid circular reference
class ImageStream;

using namespace Platform;
using namespace Platform::Collections;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace Windows::Foundation::Numerics;
using namespace Windows::Media::SpeechRecognition;
using namespace Windows::Graphics::Holographic;
using namespace Windows::UI::Input::Spatial;
using namespace concurrency;
using namespace Windows::Perception::Spatial;

class MV_UI
{
public:
	enum MeshDisplayMode
	{
		None,
		DepthOnly,
		Wire,
		Solid
	};

	MV_UI(Medical_Volume_Hololens* const medical_volume, ImageStream* const image_stream);
	~MV_UI();
	void Update(HolographicFrame^ newholographicFrame, SpatialCoordinateSystem^ coordinateSystem, SpatialInteractionSourceState^ pointerState);
	void Release();
	MV_UI::MeshDisplayMode GetMeshDisplayMode();

private:
	enum InteractionMode
	{
		SlicePosition,
		Threshold,
		Rotation
	};
	InteractionMode imode = InteractionMode::SlicePosition;

	MeshDisplayMode meshdisplaymode = MV_UI::MeshDisplayMode::Solid;

	Medical_Volume_Hololens* med_vol;
	ImageStream* image_stream;

	void CheckForUserInput(SpatialInteractionSourceState^ pointerState);
	void VerbalInputStateChange(SpeechRecognizer ^sender, SpeechRecognizerStateChangedEventArgs ^args);
	void VerbalInputReceived(SpeechContinuousRecognitionSession ^sender, SpeechContinuousRecognitionResultGeneratedEventArgs ^args);
	void ChangePosition(SpatialPointerPose^ spp);

	void SpatialInteractionDetected(SpatialInteractionManager^, SpatialInteractionDetectedEventArgs^);
	void Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args);
	float last_scroll_value = 0;

	void NavigationStarted(SpatialGestureRecognizer^ sender, SpatialNavigationStartedEventArgs^ args);
	void NavigationUpdated(SpatialGestureRecognizer^ sender, SpatialNavigationUpdatedEventArgs^ args);
	void NavigationCompleted(SpatialGestureRecognizer^ sender, SpatialNavigationCompletedEventArgs^ args);
	void NavigationCanceled(SpatialGestureRecognizer^ sender, SpatialNavigationCanceledEventArgs^ args);

	SpeechRecognizer^ m_speechRecognizer;
	Vector<String^>^ m_speechCommandList;
	SpeechRecognitionListConstraint^ spConstraint;
	HolographicFrame^ holographicFrame;
	SpatialCoordinateSystem^ coordinateSystem;

	bool initialized = false;

	DirectX::XMFLOAT3 two_meters_ahead(SpatialPointerPose^ spp);

	SpatialGestureRecognizer^		m_spatialgesturerecognizer;
	SpatialInteractionManager^ m_interactionManager;
};