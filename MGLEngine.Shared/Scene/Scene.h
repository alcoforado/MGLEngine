#pragma once

#include "Light.h"

class Scene {
	std::vector<PointLight> _lights;
public:
	Scene()
	{
		
	}


	void AddLight(const PointLight& light) { _lights.push_back(light); }
	

};