#pragma once

#include <Collection.h>
#include "TRM_utils.h"
#include "ProjectIncludes.h"
#include "Medical_Volume_Hololens.h"
#include "ImageStream.h"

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

	DirectX::XMFLOAT3 two_meters_ahead(SpatialPointerPose^ spp);

	SpatialGestureRecognizer^ m_spatialgesturerecognizer;
	SpatialInteractionManager^ m_interactionManager;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionDetectedEventArgs^>^ m_InteractionDetectedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialTappedEventArgs^>^ m_InteractionTappedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationStartedEventArgs^>^ m_InteractionNavigationStartedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationUpdatedEventArgs^>^ m_InteractionNavigationUpdatedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCompletedEventArgs^>^ m_InteractionNavigationCompletedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCanceledEventArgs^>^ m_InteractionNavigationCanceledHandler;
	TypedEventHandler<SpeechRecognizer ^, SpeechRecognizerStateChangedEventArgs ^>^ m_SpeechRecognzerStateChangedHandler;
	TypedEventHandler<SpeechContinuousRecognitionSession ^, SpeechContinuousRecognitionResultGeneratedEventArgs ^>^ m_SpeechRecognzerResultGeneratedHandler;
	Windows::Foundation::EventRegistrationToken m_InteractionDetectedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionTappedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationStartedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationUpdatedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationCompletedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationCanceledToken;
	Windows::Foundation::EventRegistrationToken m_SpeechRecognzerStateChangedToken;
	Windows::Foundation::EventRegistrationToken m_SpeechRecognzerResultGeneratedToken;
};