#pragma once

#include <MGLEngine.Shared/Scene/Camera.h>
#include "FrameTickSource.h"
#include "KeyboardSource.h"
#include "../CommandQueue/CommandDispatcher.h"
class IMGLEvents
{
public:
	//Event Subscribing
	virtual FrameTickSource::Observable& OnFrameTick() = 0;
	virtual IObservable<Camera>& OnCameraChange() = 0;
	virtual IObservable<KeyboardEvent>& OnKeyboardPress() = 0;
	virtual CommandDispatcher& GetCommandDispatcher() = 0;



};