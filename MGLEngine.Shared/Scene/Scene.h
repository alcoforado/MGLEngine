#pragma once

#include "Light.h"
#include <MGLEngine.Shared/Utils/eassert.h>
class ResourceManager;
class Scene {
	std::vector<PointLight> _lights;
	bool isInitialized = false;
public:
	Scene()
	{
		
	}

	void Initialize(ResourceManager& resMng);
	void AddLight(const PointLight& light) { 
		eassert(!isInitialized, "Already Inititalized"); 
		_lights.push_back(light); 
	}
	

};