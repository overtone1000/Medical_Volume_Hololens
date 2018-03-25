#pragma once

#include <mutex>

using namespace Windows::UI::Input::Spatial;
using namespace Windows::Foundation::Numerics;

//Children of this inheritable class can be the recipient of user interactions through the MV_UI class
class UserInputInterface
{
protected:
	float3 last_scroll_value = float3(0, 0, 0);

public:
	static std::mutex interaction_mutex;
	static UserInputInterface* current_input_recipient; //getting access read violations sourcereleased happens. Trying to mitigate.
	virtual void Tapped(SpatialGestureRecognizer ^ sender, SpatialTappedEventArgs ^ args) = 0;
	
	virtual void SourceDetected(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args) = 0;
	virtual void SourcePressed(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args) = 0;
	virtual void SourceReleased(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args) = 0;
	virtual void SourceLost(SpatialInteractionManager^ sender, SpatialInteractionSourceEventArgs^ args) = 0;

	virtual void NavigationStarted(SpatialGestureRecognizer^ sender, SpatialNavigationStartedEventArgs^ args) = 0;
	virtual void NavigationUpdated(SpatialGestureRecognizer^ sender, SpatialNavigationUpdatedEventArgs^ args) = 0;
	virtual void NavigationCompleted(SpatialGestureRecognizer^ sender, SpatialNavigationCompletedEventArgs^ args) = 0;
	virtual void NavigationCanceled(SpatialGestureRecognizer^ sender, SpatialNavigationCanceledEventArgs^ args) = 0;
};