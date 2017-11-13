#pragma once

#include <Collection.h>
#include "TRM_utils.h"
#include "ProjectIncludes.h"
#include "Medical_Volume_Hololens.h"
#include "ImageStream.h"
#include "Holographic_Cursor.h"
#include "ButtonTypes.h"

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

//#define EMULATING;

class MV_UI : ButtonHandler
{
public:
	enum MeshDisplayMode
	{
		None,
		DepthOnly,
		Wire,
		Solid
	};

	MV_UI(Holographic_Cursor* const hcursor, Medical_Volume_Hololens* const medical_volume, ImageStream* const image_stream);
	~MV_UI();
	void Update(HolographicFrame^ newholographicFrame, SpatialCoordinateSystem^ coordinateSystem, SpatialInteractionSourceState^ pointerState);
	void Release();
	MV_UI::MeshDisplayMode GetMeshDisplayMode();
	void Button_Move_Action(long long currenttime) { TRM_utils::debug("Move in MV_UI called."); }
	void Button_Windowing_Action(long long currenttime) { TRM_utils::debug("Windowing in MV_UI called."); }
	void Button_Scaling_Action(long long currenttime) { TRM_utils::debug("Scaling in MV_UI called."); }
private:
	enum InteractionMode
	{
		SlicePosition,
		Threshold,
		Windowing,
		Rotation
	};
	InteractionMode imode = InteractionMode::SlicePosition;

#ifdef EMULATING
	MeshDisplayMode meshdisplaymode = MV_UI::MeshDisplayMode::Solid;
#else
	MeshDisplayMode meshdisplaymode = MV_UI::MeshDisplayMode::DepthOnly;
#endif
	
	Holographic_Cursor* cursor;
	Medical_Volume_Hololens* med_vol;
	ImageStream* image_stream;

	void CheckForUserInput(SpatialInteractionSourceState^ pointerState);
	void VerbalInputStateChange(SpeechRecognizer ^sender, SpeechRecognizerStateChangedEventArgs ^args);
	void VerbalInputReceived(SpeechContinuousRecognitionSession ^sender, SpeechContinuousRecognitionResultGeneratedEventArgs ^args);

	void SpatialInteractionDetected(SpatialInteractionManager^, SpatialInteractionDetectedEventArgs^);
	void Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args);
	
	float3 last_scroll_value = float3(0,0,0);
	float position_coefficient = 1.0f;
	float threshold_coefficient = 200.0f;
	float windowing_coefficient = 100.0f;


	void SourceDetected(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourcePressed(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceReleased(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);
	void SourceLost(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args);

	void NavigationStarted(SpatialGestureRecognizer^ sender, SpatialNavigationStartedEventArgs^ args);
	void NavigationUpdated(SpatialGestureRecognizer^ sender, SpatialNavigationUpdatedEventArgs^ args);
	void NavigationCompleted(SpatialGestureRecognizer^ sender, SpatialNavigationCompletedEventArgs^ args);
	void NavigationCanceled(SpatialGestureRecognizer^ sender, SpatialNavigationCanceledEventArgs^ args);

	SpeechRecognizer^ m_speechRecognizer;
	Vector<String^>^ m_speechCommandList;
	SpeechRecognitionListConstraint^ spConstraint;
	HolographicFrame^ holographicFrame;
	SpatialCoordinateSystem^ coordinateSystem;

	DirectX::XMFLOAT3 meters_ahead(SpatialPointerPose^ spp, float metersahead);

	SpatialGestureRecognizer^ m_spatialgesturerecognizer;
	SpatialInteractionManager^ m_interactionManager;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>^ m_SourceDetectedHandler;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>^ m_SourcePressedHandler;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>^ m_SourceReleasedHandler;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>^ m_SourceLostHandler;
	TypedEventHandler<SpatialInteractionManager^, SpatialInteractionDetectedEventArgs^>^ m_InteractionDetectedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialTappedEventArgs^>^ m_InteractionTappedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationStartedEventArgs^>^ m_InteractionNavigationStartedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationUpdatedEventArgs^>^ m_InteractionNavigationUpdatedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCompletedEventArgs^>^ m_InteractionNavigationCompletedHandler;
	TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCanceledEventArgs^>^ m_InteractionNavigationCanceledHandler;
	TypedEventHandler<SpeechRecognizer ^, SpeechRecognizerStateChangedEventArgs ^>^ m_SpeechRecognzerStateChangedHandler;
	TypedEventHandler<SpeechContinuousRecognitionSession ^, SpeechContinuousRecognitionResultGeneratedEventArgs ^>^ m_SpeechRecognzerResultGeneratedHandler;
	Windows::Foundation::EventRegistrationToken m_SourceDetectedToken;
	Windows::Foundation::EventRegistrationToken m_SourcePressedToken;
	Windows::Foundation::EventRegistrationToken m_SourceReleasedToken;
	Windows::Foundation::EventRegistrationToken m_SourceLostToken;
	Windows::Foundation::EventRegistrationToken m_InteractionDetectedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionTappedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationStartedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationUpdatedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationCompletedToken;
	Windows::Foundation::EventRegistrationToken m_InteractionNavigationCanceledToken;
	Windows::Foundation::EventRegistrationToken m_SpeechRecognzerStateChangedToken;
	Windows::Foundation::EventRegistrationToken m_SpeechRecognzerResultGeneratedToken;
};