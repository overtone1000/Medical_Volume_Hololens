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
			TRM::Output::debug("Starting speech recognizer.");
			m_speechRecognizer->ContinuousRecognitionSession->StartAsync();
		}
		else
		{
			TRM::Output::debug("Speech recognizer did not compile.");
		}
	});

	m_SpeechRecognzerStateChangedHandler =   ref new TypedEventHandler<SpeechRecognizer ^, SpeechRecognizerStateChangedEventArgs ^>
		(std::bind(&MV_UI::VerbalInputStateChange, this, std::placeholders::_1, std::placeholders::_2));

	m_SpeechRecognzerResultGeneratedHandler =	ref new TypedEventHandler<SpeechContinuousRecognitionSession^, SpeechContinuousRecognitionResultGeneratedEventArgs^>
		(std::bind(&MV_UI::VerbalInputReceived, this, std::placeholders::_1, std::placeholders::_2));

	m_SpeechRecognzerStateChangedToken = m_speechRecognizer->StateChanged += m_SpeechRecognzerStateChangedHandler;
	m_SpeechRecognzerResultGeneratedToken= m_speechRecognizer->ContinuousRecognitionSession->ResultGenerated += m_SpeechRecognzerResultGeneratedHandler;

	this->med_vol->EnableRendering();
	//UserInputInterface::current_input_recipient = medical_volume;
	UserInputInterface::current_input_recipient = image_stream;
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
			TRM::Output::debug("User input received.");
			//handler->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
			//handler->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Coronal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		}
	}
	
	//For debugging	
	SpatialPointerPose^ spp_d = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
	if (spp_d != nullptr)
	{
		//handler->SetOrientation(two_HolographicSpaceCalculations::meters_ahead(spp_d), Medical_Structs::Anatomic_Orientation::Default, spp_d->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
		//TRM::Output::debug("Debug reorientation");
		//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp_d->Head);
	}
		
}

void MV_UI::VerbalInputStateChange(SpeechRecognizer ^sender, SpeechRecognizerStateChangedEventArgs ^args)
{
	if (args->State==SpeechRecognizerState::SoundStarted)
	{
		TRM::Output::debug("Speech Recognition: Sound Started.");
	}
	else if (args->State == SpeechRecognizerState::SoundEnded)
	{
		TRM::Output::debug("Speech Recognition: Sound Ended.");
	}
	else if (args->State==SpeechRecognizerState::SpeechDetected)
	{
		TRM::Output::debug("Speech Recognition: Speech Detected.");
	}
	else if (args->State==SpeechRecognizerState::Capturing)
	{
		TRM::Output::debug("Speech Recognition: Capturing.");
	}
	else if (args->State==SpeechRecognizerState::Processing)
	{
		TRM::Output::debug("Speech Recognition: Processing.");
	}
	else
	{
		TRM::Output::debug("Speech Recognition: " + TRM::Strings::tostring((long long)args->State));
	}
}

void MV_UI::VerbalInputReceived(SpeechContinuousRecognitionSession ^sender, SpeechContinuousRecognitionResultGeneratedEventArgs ^args)
{
	TRM::Output::debug("Interpreting speech recognition. Confidence of a match is " + TRM::Strings::tostring((float)args->Result->RawConfidence));
	if (args->Result->RawConfidence > 0.5f)
	{
		unsigned int i;
		if (m_speechCommandList->IndexOf(args->Result->Text, &i))
		{
			switch (i)
			{
			case 0: //Reposition
			{TRM::Output::debug("Verbal reposition requested.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->model->SetPosition_1secTransition(HolographicSpaceCalculations::meters_ahead(spp,2.0f), holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); //provided in 100 nanosecond intervals
			}
			break;
			case 1: //Test
			{TRM::Output::debug("Verbal request test functional if this output is visible."); }
			break;
			case 2: //Axial inherent_model_rotation
			{TRM::Output::debug("Verbal request for axial orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Axial, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 3: //Sagittal inherent_model_rotation
			{TRM::Output::debug("Verbal request for sagittal orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Sagittal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 4: //Coronal inherent_model_rotation
			{TRM::Output::debug("Verbal request for coronal orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Coronal, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 5: //Default inherent_model_rotation
			{TRM::Output::debug("Verbal request for default orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Default, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 6: //Bottom inherent_model_rotation
			{TRM::Output::debug("Verbal request for bottom orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Bottom, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 7: //Side inherent_model_rotation
			{TRM::Output::debug("Verbal request for side orientation received.");
			SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
			med_vol->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), Anatomic_Orientation::Side, spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime); }
			break;
			case 8: //Meshdisplaymodenone
			{
				TRM::Output::debug("Verbal request for no mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::None;
			}
			break;
			case 9: //Meshdisplaymodedepth
			{
				TRM::Output::debug("Verbal request for depth mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::DepthOnly;
			}
			break;
			case 10: //Meshdisplaymodewire
			{
				TRM::Output::debug("Verbal request for wire mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::Wire;
			}
			break;
			case 11: //Meshdisplaymodesolid
			{
				TRM::Output::debug("Verbal request for solid mesh received.");
				this->meshdisplaymode=MV_UI::MeshDisplayMode::Solid;
			}
			break;
			case 12: //FloatingSlice
			{
				TRM::Output::debug("Verbal request for floating slice received.");
				//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				med_vol->SetDisplayMode(Medical_Structs::DisplayMode::FloatingSlice);
				//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp->Head);
			}
			break;
			case 13: //LockSlice
			{
				TRM::Output::debug("Verbal request for locked slice received.");
				//SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				med_vol->SetDisplayMode(Medical_Structs::DisplayMode::LockedSlice);
				//handler->ReorientSlice(this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime, spp->Head);
			}
			break;
			case 14: //Default windows
			{
				TRM::Output::debug("Verbal request for default windows received.");
				med_vol->SetDefaultWindows();
			}
			break;
			case 15: //Soft tissue windows
			{
				TRM::Output::debug("Verbal request for soft tissue windows received.");
				med_vol->SetWindows(50, 250);
			}
			break;
			case 16: //Bone windows
			{
				TRM::Output::debug("Verbal request for bone windows received.");
				med_vol->SetWindows(400, 1800);
			}
			break;
			case 17: //Lung windows
			{
				TRM::Output::debug("Verbal request for lung windows received.");
				med_vol->SetWindows(-550, 1600);
			}
			break;
			case 18://Show slice
			{
				TRM::Output::debug("Verbal request to show slice received.");
				med_vol->SetSliceDisplay(true);
			}
			break;
			case 19://Hide slice
			{
				TRM::Output::debug("Verbal request to hide slice received.");
				med_vol->SetSliceDisplay(false);
			}
			break;
			case 20://Show threshold
			{
				TRM::Output::debug("Verbal request to show threshold received.");
				med_vol->SetSliceDisplay(true);
				med_vol->SetOverlay(true);
			}
			break;
			case 21://Hide threshold
			{
				TRM::Output::debug("Verbal request to hide threshold received.");
				//handler->SetSliceDisplay(false);
				med_vol->SetOverlay(false);
			}
			break;
			case 22://interaction mode slice position
			{
				TRM::Output::debug("Verbal request for slice position mode recieved.");
				//imode = InteractionMode::SlicePosition;
			}
			break;
			case 23://interaction mode threshold
			{
				TRM::Output::debug("Verbal request for threshold mode recieved.");
				//imode = InteractionMode::Threshold;
				med_vol->SetOverlay(true);
			}
			break;
			case 24://interaction mode windowing
			{
				TRM::Output::debug("Verbal request for windowing mode recieved.");
				//imode = InteractionMode::Windowing;
				med_vol->SetOverlay(true);
			}
			break;
			case 25://interaction mode rotation
			{
				TRM::Output::debug("Verbal request for rotation mode recieved.");
				//imode = InteractionMode::Rotation;
			}
			break;
			case 26://build marchingcubes
			{
				TRM::Output::debug("Verbal request to build marching cubes recieved.");
				med_vol->RunMC();
			}
			break;
			case 27://Show volume
			{
				TRM::Output::debug("Show volume request recieved.");
				med_vol->EnableRendering();
			}
			break;
			case 28://Hide volume
			{
				TRM::Output::debug("Hide volume request recieved.");
				med_vol->DisableRendering();
			}
			break;
			case 29://Show stream
			{
				TRM::Output::debug("Show stream request recieved.");
				//image_stream->EnableRendering();
			}
			break;
			case 30://Hide stream
			{
				TRM::Output::debug("Hide volume request recieved.");
				//image_stream->DisableRendering();
			}
			break;
			case 31://Reposition stream
			{
				TRM::Output::debug("Reposition stream request receied.");
				SpatialPointerPose^ spp = SpatialPointerPose::TryGetAtTimestamp(this->coordinateSystem, this->holographicFrame->CurrentPrediction->Timestamp);
				//image_stream->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp,2.0f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
			}
			break;
			default:
			{
				TRM::Output::debug("Recognized verbal request, but no corresponding defined action.");
			}
			break;
			}
		}
	}
}


void MV_UI::SpatialInteractionDetected(SpatialInteractionManager ^ sender, SpatialInteractionDetectedEventArgs ^ args)
{
	TRM::Output::debug("Interaction detected");
	m_spatialgesturerecognizer->CaptureInteraction(args->Interaction);
}

void MV_UI::Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs	 ^ args)
{
	TRM::Output::debug(TRM::Strings::tostring(args->TapCount) + " tap detected");

	if (args->TapCount == 2)
	{
		//Double tap is a good place for debug stuff
		SpatialPointerPose^ spp = args->TryGetPointerPose(this->coordinateSystem); //This is preferred. This is the position when the gesture was detected.

		image_stream->EnableRendering();
		med_vol->DisableRendering();
		image_stream->SetOrientation(HolographicSpaceCalculations::meters_ahead(spp, 0.5f), spp->Head, this->holographicFrame->CurrentPrediction->Timestamp->TargetTime.UniversalTime);
	}

	UserInputInterface* uir = UserInputInterface::current_input_recipient;
	if (uir)
	{
		uir->Tapped(sender, args);
	}
}

void MV_UI::SourceDetected(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	UserInputInterface::interaction_mutex.lock();
	TRM::Output::debug("Source detected");
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ShowCursor(currenttime);

		UserInputInterface* uir = UserInputInterface::current_input_recipient;
		if (uir)
		{
			uir->SourceDetected(sender, args);
		}
	}
	UserInputInterface::interaction_mutex.unlock();
}

void MV_UI::SourcePressed(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	UserInputInterface::interaction_mutex.lock();
	TRM::Output::debug("Source pressed");
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ClickDown(currenttime);

		UserInputInterface* uir = UserInputInterface::current_input_recipient;
		if (uir)
		{
			uir->SourcePressed(sender, args);
		}

		IntersectableObject* object = IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->Pressed(currenttime);
		}
	}
	UserInputInterface::interaction_mutex.unlock();
}

void MV_UI::SourceReleased(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	UserInputInterface::interaction_mutex.lock();
	TRM::Output::debug("Source released");
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->ClickRelease(currenttime);

		UserInputInterface* uir = UserInputInterface::current_input_recipient;
		if (uir)
		{
			uir->SourceReleased(sender, args);
		}

		IntersectableObject* object = IntersectableObject::GetFocusedObject();
		if (object)
		{
			object->Released(currenttime);
		}
	}
	UserInputInterface::interaction_mutex.unlock();
}

void MV_UI::SourceLost(SpatialInteractionManager ^ sender, SpatialInteractionSourceEventArgs ^ args)
{
	UserInputInterface::interaction_mutex.lock();
	TRM::Output::debug("Source lost");
	if (args->State->Source->Kind == Windows::UI::Input::Spatial::SpatialInteractionSourceKind::Hand)
	{
		long long currenttime = args->State->Timestamp->TargetTime.UniversalTime;
		cursor->HideCursor(currenttime);

		UserInputInterface* uir = UserInputInterface::current_input_recipient;
		if (uir)
		{
			uir->SourceLost(sender, args);
		}
	}
	UserInputInterface::interaction_mutex.unlock();
}

void MV_UI::NavigationStarted(SpatialGestureRecognizer ^ sender, SpatialNavigationStartedEventArgs ^ args)
{
	TRM::Output::debug("Navigation started");
	UserInputInterface* uir = UserInputInterface::current_input_recipient;
	if (uir)
	{
		uir->NavigationStarted(sender, args);
	}
}

void MV_UI::NavigationUpdated(SpatialGestureRecognizer ^ sender, SpatialNavigationUpdatedEventArgs ^ args)
{
	UserInputInterface* uir = UserInputInterface::current_input_recipient;
	if (uir)
	{
		uir->NavigationUpdated(sender, args);
	}
	
}

void MV_UI::NavigationCompleted(SpatialGestureRecognizer ^ sender, SpatialNavigationCompletedEventArgs ^ args)
{
	TRM::Output::debug("Navigation completed");
	UserInputInterface* uir = UserInputInterface::current_input_recipient;
	if (uir)
	{
		uir->NavigationCompleted(sender, args);
	}
}

void MV_UI::NavigationCanceled(SpatialGestureRecognizer ^ sender, SpatialNavigationCanceledEventArgs ^ args)
{
	TRM::Output::debug("Navigation cancelled");
	UserInputInterface* uir = UserInputInterface::current_input_recipient;
	if (uir)
	{
		uir->NavigationCanceled(sender, args);
	}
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
