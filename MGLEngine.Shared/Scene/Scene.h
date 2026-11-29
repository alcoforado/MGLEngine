#pragma once

#include "Light.h"

class Scene {
	Light camLight;
	std::vector<Light> _lights;
public:
	Scene()
	{
		
	}

	void SetLights(std::vector<Light> lights)
	{
		_lights = lights;
	}

	void SetCamLight(float ambientLight, glm::vec3 lcolor)
	{
		camLight.color=lcolor;
		camLight.ambientStrength = ambientLight;

	}

};