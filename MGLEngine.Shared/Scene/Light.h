#pragma once
#include <glm/glm.hpp>

enum LightPositioning {
	ABSOLUTE,
	RELATIVE_TO_CAMERA

};

class PointLight {
public:
	glm::vec3 pos;
	glm::vec3 color;
	float ambientStrength;
	LightPositioning positioning;
	



public:
	

	
};