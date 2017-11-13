#include "pch.h"
#include "MV_UI.h"

MV_UI::MV_UI(Holographic_Cursor* const hcursor, Medical_Volume_Hololens* const medical_volume, ImageStream* const image_stream)
{
	this->cursor = hcursor;
	this->med_vol = medical_volume;
	this->image_stream = image_stream;

	SpatialGestureSettings gestures = SpatialGestureSettings::NavigationX | SpatialGestureSettings::NavigationY | SpatialGestureSettings::NavigationZ | SpatialGestureSettings::Tap | SpatialGestureSettings::DoubleTap;
	m_spatialgesturerecognizer = ref new SpatialGestureRecognizer(gestures);

	m_interactionManager = SpatialInteractionManager::GetForCurrentView();

	//These handle basic stuff for all sources (gestures, voice, and device)
	m_SourceDetectedHandler = ref new TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>
		(std::bind(&MV_UI::SourceDetected, this, std::placeholders::_1, std::placeholders::_2));
	m_SourcePressedHandler = ref new TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>
		(std::bind(&MV_UI::SourcePressed, this, std::placeholders::_1, std::placeholders::_2));
	m_SourceReleasedHandler = ref new TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>
		(std::bind(&MV_UI::SourceReleased, this, std::placeholders::_1, std::placeholders::_2));
	m_SourceLostHandler = ref new TypedEventHandler<SpatialInteractionManager^, SpatialInteractionSourceEventArgs^>
		(std::bind(&MV_UI::SourceLost, this, std::placeholders::_1, std::placeholders::_2));
	
	//These is the initial filter for specific interactions from all sources
	m_InteractionDetectedHandler = ref new TypedEventHandler<SpatialInteractionManager^, SpatialInteractionDetectedEventArgs^>
		(std::bind(&MV_UI::SpatialInteractionDetected, this, std::placeholders::_1, std::placeholders::_2));
	
	//These are specific interactions that are child events of the above interaction detected event
	m_InteractionTappedHandler = ref new TypedEventHandler<SpatialGestureRecognizer^, SpatialTappedEventArgs^>
		(std::bind(&MV_UI::Tapped, this, std::placeholders::_1, std::placeholders::_2));
	m_InteractionNavigationStartedHandler = ref new TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationStartedEventArgs^>
		(std::bind(&MV_UI::NavigationStarted, this, std::placeholders::_1, std::placeholders::_2));
	m_InteractionNavigationUpdatedHandler = ref new TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationUpdatedEventArgs^>
		(std::bind(&MV_UI::NavigationUpdated, this, std::placeholders::_1, std::placeholders::_2));
	m_InteractionNavigationCompletedHandler = ref new TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCompletedEventArgs^>
		(std::bind(&MV_UI::NavigationCompleted, this, std::placeholders::_1, std::placeholders::_2));
	m_InteractionNavigationCanceledHandler = ref new TypedEventHandler<SpatialGestureRecognizer^, SpatialNavigationCanceledEventArgs^>
		(std::bind(&MV_UI::NavigationCanceled, this, std::placeholders::_1, std::placeholders::_2));

	m_SourceDetectedToken = m_interactionManager->SourceDetected += m_SourceDetectedHandler;
	m_SourcePressedToken = m_interactionManager->SourcePressed += m_SourcePressedHandler;
	m_SourceReleasedToken = m_interactionManager->SourceReleased += m_SourceReleasedHandler;
	m_SourceLostToken = m_interactionManager->SourceLost += m_SourceLostHandler;
	m_InteractionDetectedToken = m_interactionManager->InteractionDetected += m_InteractionDetectedHandler;
	m_InteractionTappedToken=	m_spatialgesturerecognizer->Tapped += m_InteractionTappedHandler;
	m_InteractionNavigationStartedToken =m_spatialgesturerecognizer->NavigationStarted += m_InteractionNavigationStartedHandler;
	m_InteractionNavigationUpdatedToken =m_spatialgesturerecognizer->NavigationUpdated += m_InteractionNavigationUpdatedHandler;
	m_InteractionNavigationCompletedToken =m_spatialgesturerecognizer->NavigationCompleted += m_InteractionNavigationCompletedHandler;
	m_InteractionNavigationCanceledToken =m_spatialgesturerecognizer->NavigationCanceled += m_InteractionNavigationCanceledHandler;

	m_speechRecognizer = ref new SpeechRecognizer();
	m_speechCommandList = ref new Vector<String^>();
	
	m_speechCommandList->Clear();
	m_speechCommandList->Append(StringReference(L"RepositionVolume"));
	m_speechCommandList->Append(StringReference(L"Test"));
	m_speechCommandList->Append(StringReference(L"AxialView"));
	m_speechCommandList->Append(StringReference(L"SagittalView"));
	m_speechCommandList->Append(StringReference(L"CoronalView"));
	m_speechCommandList->Append(StringReference(L"DefaultView"));
	m_speechCommandList->Append(StringReference(L"BottomView"));
	m_speechCommandList->Append(StringReference(L"SideView"));
	m_speechCommandList->Append(StringReference(L"MeshDisplayModeNone"));
	m_speechCommandList->Append(StringReference(L"MeshDisplayModeDepth"));
	m_speechCommandList->Append(StringReference(L"MeshDisplayModeWire"));
	m_speechCommandList->Append(StringReference(L"MeshDisplayModeSolid"));
	m_speechCommandList->Append(StringReference(L"FloatingSlice"));
	m_speechCommandList->Append(StringReference(L"LockSlice"));
	m_speechCommandList->Append(StringReference(L"DefaultWindows"));
	m_speechCommandList->Append(StringReference(L"SoftTissueWindows"));
	m_speechCommandList->Append(StringReference(L"BoneWindows"));
	m_speechCommandList->Append(StringReference(L"LungWindows"));
	m_speechCommandList->Append(StringReference(L"ShowSlice"));
	m_speechCommandList->Append(StringReference(L"HideSlice"));
	m_speechCommandList->Append(StringReference(L"ShowThreshold"));
	m_speechCommandList->Append(StringReference(L"HideThreshold"));
	m_speechCommandList->Append(StringReference(L"InteractionModeSlicePosition"));
	m_speechCommandList->Append(StringReference(L"InteractionModeThreshold"));
	m_speechCommandList->Append(StringReference(L"InteractionModeWindowing"));
	m_speechCommandList->Append(StringReference(L"InteractionModeRotation"));
	m_speechCommandList->Append(StringReference(L"BuildMarchingCubes"));
	
	m_speechCommandList->Append(StringReference(L"ShowVolume"));
	m_speechCommandList->Append(StringReference(L"HideVolume"));
	m_speechCommandList->Append(StringReference(L"ShowStream"));
	m_speechCommandList->Append(StringReference(L"HideStream"));
	m_speechCommandList->Append(StringReference(L"RepositionStream"));

	spConstraint = ref new SpeechRecognitionListConstraint(m_speechCommandList);
	m_speechRecognizer->Constraints->Clear();
	m_speechRecognizer->Constraints->Append(spConstraint);

	create_task(m_speechRecognizer->CompileConstraintsAsync()).then
	([this](SpeechRecognitionCompilationResult^ compilationResult)
	{
		if (compilationResult->Status == SpeechRecognitionResultStatus::Success)
		{
			TRM_utils::debug("Starting speech recognizer.");
			m_speechRecognizer->ContinuousRecognitionSession->StartAsync();
		}
		else
		{
			TRM_utils::debug("Speech recognizer did not compile.");
		}
	});

	m_SpeechRecognzerStateChangedHandler =   ref new TypedEventHandler<SpeechRecognizer ^, SpeechRecognizerStateChangedEventArgs ^>
		(std::bind(&MV_UI::VerbalInputStateChange, this, std::placeholders::_1, std::placeholders::_2));

	m_SpeechRecognzerResultGeneratedHandler =	ref new TypedEventHandler<SpeechContinuousRecognitionSession^, SpeechContinuousRecognitionResultGeneratedEventArgs^>
		(std::bind(&MV_UI::VerbalInputReceived, this, std::placeholders::_1, std::placeholders::_2));

	m_SpeechRecognzerStateChangedToken = m_speechRecognizer->StateChanged += m_SpeechRecognzerStateChangedHandler;
	m_SpeechRecognzerResultGeneratedToken= m_speechRecognizer->ContinuousRecognitionSession->ResultGenerated += m_SpeechRecognzerResultGeneratedHandler;
}

MV_UI::~MV_UI()
{
	m_interactionManager->SourceDetected -= m_SourceDetectedToken;
	m_interactionManager->SourcePressed -= m_SourcePressedToken;
	m_interactionManager->SourceReleased -= m_SourceReleasedToken;
	m_interactionManager->SourceLost -= m_SourceLostToken;
	m_interactionManager->InteractionDetected -= m_InteractionDetectedToken;
	m_spatialgesturerecognizer->Tapped -= m_InteractionDetectedToken;
	m_spatialgesturerecognizer->NavigationStarted -= m_InteractionDetectedToken;
	m_spatialgesturerecognizer->NavigationUpdated -= m_InteractionDetectedToken;
	m_spatialgesturerecognizer->NavigationCompleted -= m_InteractionDetectedToken;
	m_spatialgesturerecognizer->NavigationCanceled -= m_InteractionDetectedToken;
	m_speechRecognizer->StateChanged -= m_InteractionDetectedToken;
	m_speechRecognizer->ContinuousRecognitionSession->ResultGenerated -= m_InteractionDetectedToken;
	m_speechRecognizer->StateChanged -= m_SpeechRecognzerStateChangedToken;
	m_speechRecognizer->ContinuousRecognitionSession->ResultGenerated -= m_SpeechRecognzerResultGeneratedToken;

	this->Release();
}

void MV_UI::Update(HolographicFrame^ newholographicFrame, SpatialCoordinateSystem^ coordinateSystem, SpatialInteractionSourceState^ pointerState)
{

	this->holographicFrame = newholographicFrame;
	this->coordinateSystem = coordinateSystem;
	this->CheckForUserInput(pointerState);
}

void MV_UI::CheckForUserInput(SpatialInteractionSourceState^ pointerState)
{
	if (pointerState != nullptr)
	{
		SpatialPointerPose^ spp = pointerState->TryGetPointerPose(coordinateSystem);
		if (spp != nullptr)
		{
			TRM_utils::debug("User input received.");
			//handler->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
			//handler->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Coronal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		}
	}
	
	//For debugging	
	SpatialPointerPose^ spp_d = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
	if (spp_d != nullptr)
	{
		//handler->SetOrientation(two_meters_ahead(spp_d), Medical_Structs::Anatomic_Orientation::Default, spp_d->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		//TRM_utils::debug("Debug reorientation");
		//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp_d->Head);
	}
		
}

void MV_UI::VerbalInputStateChange(SpeechRecognizer ^sender, SpeechRecognizerStateChangedEventArgs ^args)
{
	if (args->State==SpeechRecognizerState::SoundStarted)
	{
		TRM_utils::debug("Speech Recognition: Sound Started.");
	}
	else if (args->State == SpeechRecognizerState::SoundEnded)
	{
		TRM_utils::debug("Speech Recognition: Sound Ended.");
	}
	else if (args->State==SpeechRecognizerState::SpeechDetected)
	{
		TRM_utils::debug("Speech Recognition: Speech Detected.");
	}
	else if (args->State==SpeechRecognizerState::Capturing)
	{
		TRM_utils::debug("Speech Recognition: Capturing.");
	}
	else if (args->State==SpeechRecognizerState::Processing)
	{
		TRM_utils::debug("Speech Recognition: Processing.");
	}
	else
	{
		TRM_utils::debug("Speech Recognition: " + TRM_utils::tostring((long long)args->State));
	}
}

void MV_UI::VerbalInputReceived(SpeechContinuousRecognitionSession ^sender, SpeechContinuousRecognitionResultGeneratedEventArgs ^args)
{
	TRM_utils::debug("Interpreting speech recognition. Confidence of a match is " + TRM_utils::tostring((float)args->Result->RawConfidence));
	if (args->Result->RawConfidence > 0.5f)
	{
		unsigned int i;
		if (m_speechCommandList->IndexOf(args->Result->Text, &i))
		{
			switch (i)
			{
			case 0: //Reposition
			{TRM_utils::debug("Verbal reposition requested.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->model->SetPosition_1secTransition(meters_ahead(spp,2.0f), holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); //provided in 100 nanosecond intervals
			}
			break;
			case 1: //Test
			{TRM_utils::debug("Verbal request test functional if this output is visible."); }
			break;
			case 2: //Axial inherent_model_rotation
			{TRM_utils::debug("Verbal request for axial orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Axial, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 3: //Sagittal inherent_model_rotation
			{TRM_utils::debug("Verbal request for sagittal orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Sagittal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 4: //Coronal inherent_model_rotation
			{TRM_utils::debug("Verbal request for coronal orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Coronal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 5: //Default inherent_model_rotation
			{TRM_utils::debug("Verbal request for default orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 6: //Bottom inherent_model_rotation
			{TRM_utils::debug("Verbal request for bottom orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Bottom, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 7: //Side inherent_model_rotation
			{TRM_utils::debug("Verbal request for side orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Side, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 8: //Meshdisplaymodenone
			{
				TRM_utils::debug("Verbal request for no mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::None;
			}
			break;
			case 9: //Meshdisplaymodedepth
			{
				TRM_utils::debug("Verbal request for depth mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::DepthOnly;
			}
			break;
			case 10: //Meshdisplaymodewire
			{
				TRM_utils::debug("Verbal request for wire mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::Wire;
			}
			break;
			case 11: //Meshdisplaymodesolid
			{
				TRM_utils::debug("Verbal request for solid mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::Solid;
			}
			break;
			case 12: //FloatingSlice
			{
				TRM_utils::debug("Verbal request for floating slice received.");
				//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				med_vol->SetDisplayMode(Medical_Structs::DisplayMode::FloatingSlice);
				//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp->Head);
			}
			break;
			case 13: //LockSlice
			{
				TRM_utils::debug("Verbal request for locked slice received.");
				//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				med_vol->SetDisplayMode(Medical_Structs::DisplayMode::LockedSlice);
				//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp->Head);
			}
			break;
			case 14: //Default windows
			{
				TRM_utils::debug("Verbal request for default windows received.");
				med_vol->SetDefaultWindows();
			}
			break;
			case 15: //Soft tissue windows
			{
				TRM_utils::debug("Verbal request for soft tissue windows received.");
				med_vol->SetWindows(50, 250);
			}
			break;
			case 16: //Bone windows
			{
				TRM_utils::debug("Verbal request for bone windows received.");
				med_vol->SetWindows(400, 1800);
			}
			break;
			case 17: //Lung windows
			{
				TRM_utils::debug("Verbal request for lung windows received.");
				med_vol->SetWindows(-550, 1600);
			}
			break;
			case 18://Show slice
			{
				TRM_utils::debug("Verbal request to show slice received.");
				med_vol->SetSliceDisplay(true);
			}
			break;
			case 19://Hide slice
			{
				TRM_utils::debug("Verbal request to hide slice received.");
				med_vol->SetSliceDisplay(false);
			}
			break;
			case 20://Show threshold
			{
				TRM_utils::debug("Verbal request to show threshold received.");
				med_vol->SetSliceDisplay(true);
				med_vol->SetOverlay(true);
			}
			break;
			case 21://Hide threshold
			{
				TRM_utils::debug("Verbal request to hide threshold received.");
				//handler->SetSliceDisplay(false);
				med_vol->SetOverlay(false);
			}
			break;
			case 22://interaction mode slice position
			{
				TRM_utils::debug("Verbal request for slice position mode recieved.");
				imode = InteractionMode::SlicePosition;
			}
			break;
			case 23://interaction mode threshold
			{
				TRM_utils::debug("Verbal request for threshold mode recieved.");
				imode = InteractionMode::Threshold;
				med_vol->SetOverlay(true);
			}
			break;
			case 24://interaction mode windowing
			{
				TRM_utils::debug("Verbal request for windowing mode recieved.");
				imode = InteractionMode::Windowing;
				med_vol->SetOverlay(true);
			}
			break;
			case 25://interaction mode rotation
			{
				TRM_utils::debug("Verbal request for rotation mode recieved.");
				imode = InteractionMode::Rotation;
			}
			break;
			case 26://build marchingcubes
			{
				TRM_utils::debug("Verbal request to build marching cubes recieved.");
				med_vol->RunMC();
			}
			break;
			case 27://Show volume
			{
				TRM_utils::debug("Show volume request recieved.");
				med_vol->EnableRendering();
			}
			break;
			case 28://Hide volume
			{
				TRM_utils::debug("Hide volume request recieved.");
				med_vol->DisableRendering();
			}
			break;
			case 29://Show stream
			{
				TRM_utils::debug("Show stream request recieved.");
				image_stream->EnableRendering();
			}
			break;
			case 30://Hide stream
			{
				TRM_utils::debug("Hide volume request recieved.");
				image_stream->DisableRendering();
			}
			break;
			case 31://Reposition stream
			{
				TRM_utils::debug("Reposition stream request receied.");
				SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				image_stream->SetOrientation(meters_ahead(spp,2.0f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
			}
			break;
			default:
			{
				TRM_utils::debug("Recognized verbal request, but no corresponding defined action.");
			}
			break;
			}
		}
	}
}


void MV_UI::SpatialInteractionDetected(SpatialInteractionManager ^ sender, SpatialInteractionDetectedEventArgs ^ args)
{
	TRM_utils::debug("Interaction detected");

	m_spatialgesturerecognizer->CaptureInteraction(args->Interaction);
}

void MV_UI::Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs	 ^ args)
{
	TRM_utils::debug(TRM_utils::tostring(args->TapCount) + " tap detected");
	
	//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
	SpatialPointerPose^ spp = args->TryGetPointerPose(this->coordinateSystem); //This is preferred. This is the position when the gesture was detected.

	if (args->TapCount == 1)
	{
		//image_stream->EnableRendering();
		//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
		//image_stream->SetOrientation(meters_ahead(spp, 0.5f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
	}
	if(args->TapCount == 2)
	{ 
		//Double tap is a good place for debug stuff
		//med_vol->DisableRendering();
		//image_stream->SetOrientation(two_meters_aheadax(spp), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		
		image_stream->DisableRendering();
		med_vol->EnableRendering();

		float min = med_vol->GetTexture()->get_minimum_value();
		float max = med_vol->GetTexture()->get_maximum_value();
		
		if (med_vol->GetSliceDisplay())
		{
			imode = InteractionMode::Windowing;
			med_vol->SetSliceDisplay(false);
			med_vol->SetRaycastDisplay(true);
			switch (med_vol->GetRaycastType())
			{
			case Medical_Volume_Hololens::RaycastingType::MIP:
			{
				med_vol->SetRaycastType(Medical_Volume_Hololens::RaycastingType::Summation);
				//med_vol->SetWindows(311110.563, 402346.719); //Center = 311110, Width = 402346 is good for current_head_view CT summation raycaster
				float adjust;
				adjust = 0.75f*(float)med_vol->GetTexture()->volumedata.depth; //assume that the densest thing is only 75% the thickness of the depth for US
				min *= adjust;
				max *= adjust;
				windowing_coefficient = (max - min) / 5.0;
				med_vol->SetWindows((max + min) / 2.0f, max - min);
				break;
			}
			case Medical_Volume_Hololens::RaycastingType::Summation:
			{
				med_vol->SetRaycastType(Medical_Volume_Hololens::RaycastingType::MIP);
				//med_vol->SetWindows(1035, 2350); //Center = 1035, Width = 2350 is good for current_head_view CT MIP raycaster
				windowing_coefficient = (max - min) / 5.0;
				med_vol->SetWindows((max + min) / 2.0f, max - min);
				break;
			}
			default:
				break;
			}
		}
		else
		{
			imode = InteractionMode::SlicePosition;
			med_vol->SetSliceDisplay(true);
			med_vol->SetRaycastDisplay(false);
			windowing_coefficient = (max - min) / 5.0;
			med_vol->SetWindows((max + min) / 2.0f, max - min);
		}
		

		SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
		med_vol->SetOrientation(meters_ahead(spp,0.5f), Anatomic_Orientation::Axial, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);

		//Sets position two meters ahead
		
		//med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		
		//
		//
		/*
			
		med_vol->SetSliceDisplay(false);
		imode = Threshold;

		//handler->StartRayCastingTest1();
		med_vol->SetOrientation(meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		med_vol->StartRayCastingTest2();
		

		med_vol->SetRaycastDisplay(true);

		
		
		//handler->RunMC(-200); //0 was too high, lots of triangles in the skin; -200 looked great
		//handler->StartMarchingCubesTest();
		*/
	}
}

void MV_UI::SourceDetected(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	if (args->State->Source->Kind==Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ShowCursor(currenttime);
		IntersectableObject* object= IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->AcquiredFocus(currenttime);
		}
	}
}

void MV_UI::SourcePressed(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ClickDown(currenttime);
		IntersectableObject* object = IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->Pressed(currenttime);
		}
	}
}

void MV_UI::SourceReleased(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ClickRelease(currenttime);
		IntersectableObject* object = IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->Released(currenttime);
		}
	}
}

void MV_UI::SourceLost(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->HideCursor(currenttime);
		//}
		IntersectableObject* object = IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->LostFocus(currenttime);
		}
	}
}

void MV_UI::NavigationStarted(SpatialGestureRecognizer ^ sender, SpatialNavigationStartedEventArgs ^ args)
{
	TRM_utils::debug("Navigation started");
	last_scroll_value = 0; //Reset scroll value no matter what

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

void MV_UI::NavigationUpdated(SpatialGestureRecognizer ^ sender, SpatialNavigationUpdatedEventArgs ^ args)
{
	//TRM_utils::debug("Navigation updated");
	float3 delta = args->NormalizedOffset - last_scroll_value;
	last_scroll_value = args->NormalizedOffset;
	
	switch (imode)
	{
	case InteractionMode::SlicePosition:
		med_vol->TexturespaceDistanceDelta(-delta.z*position_coefficient);
		break;
	case InteractionMode::Threshold:
		med_vol->OverlayThresholdDelta(delta.y*threshold_coefficient);
		break;
	case InteractionMode::Windowing:
		med_vol->DeltaWindows(delta.x*windowing_coefficient, delta.y*windowing_coefficient);
		break;
	case InteractionMode::Rotation:
		break;
	default:
		TRM_utils::debug("Undefined interaction mode.");
		break;
	}
}

void MV_UI::NavigationCompleted(SpatialGestureRecognizer ^ sender, SpatialNavigationCompletedEventArgs ^ args)
{
	TRM_utils::debug("Navigation completed");
}

void MV_UI::NavigationCanceled(SpatialGestureRecognizer ^ sender, SpatialNavigationCanceledEventArgs ^ args)
{
	TRM_utils::debug("Navigation cancelled");
}

DirectX::XMFLOAT3 MV_UI::meters_ahead(SpatialPointerPose ^ spp, float metersahead)
{
	// Get the gaze direction relative to the given coordinate system.
	const float3 headPosition = spp->Head->Position;
	const float3 headDirection = spp->Head->ForwardDirection;

	// The hologram is positioned two meters along the user's gaze direction.
	static const float distanceFromUser = metersahead; // meters
	const float3 gazeAtTwoMeters = headPosition + (distanceFromUser * headDirection);

	// This will be used as the translation component of the hologram's
	// model transform.
	return DirectX::XMFLOAT3(gazeAtTwoMeters.x, gazeAtTwoMeters.y, gazeAtTwoMeters.z);
}

void MV_UI::Release()
{
	if (m_speechRecognizer) {
		//m_speechRecognizer->Close();
	}
	if (m_speechCommandList) {
		//m_speechCommandList->Dispose();
	}
}

MV_UI::MeshDisplayMode MV_UI::GetMeshDisplayMode()
{
	return meshdisplaymode;
}
