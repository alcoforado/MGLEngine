#pragma once

#include "Light.h"
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Events/IMGLEvents.h>
#include "Camera.h"
class ResourceManager;
class Scene {
	glm::vec3 _ambientLight=glm::vec3(0,0,0);
	std::vector<PointLight> _lights;
	std::vector<unsigned> _lightsMovingWithCameraIndices;
	bool isInitialized = false;
	IMGLEvents& _events;
public:
	Scene(IMGLEvents& events)
		:_events(events)
	{
		
	}
	void SetAmbientLight(glm::vec3 ambientLight); 
	void Initialize(ResourceManager &resMngr);
	void WiringEvents(ResourceManager& resMngr);
	void AddLight(const PointLight& light) { 
		eassert(!isInitialized, "Already Inititalized"); 
		_lights.push_back(light); 
	}
	

};