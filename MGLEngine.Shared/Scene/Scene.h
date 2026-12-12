#pragma once

#include "Light.h"
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Events/IMGLEvents.h>
#include "Camera.h"
class ResourceManager;
class Scene {
	std::vector<PointLight> _lights;
	std::vector<unsigned> _lightsMovingWithCameraIndices;
	bool isInitialized = false;
public:
	Scene()
	{
		
	}

	void Initialize(ResourceManager &resMngr);
	void WiringEvents(ResourceManager& resMngr, IMGLEvents& events);
	void AddLight(const PointLight& light) { 
		eassert(!isInitialized, "Already Inititalized"); 
		_lights.push_back(light); 
	}
	

};