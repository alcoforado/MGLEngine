#pragma once
#include "json.hpp"
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <MGLEngine.Shared/Shaders/Std140Types.h>




typedef nlohmann::json json;
namespace  jsonext
{
	json SerializeAsColor(glm::vec3& v);
	json SerializeAsColor(std::vector<glm::vec3>& v);
};


namespace glm
{
	void to_json(json& j, const glm::vec2& v);
	void from_json(const json& j, glm::vec2& v);
	void to_json(json& j, const glm::vec3& v);
	void from_json(const json& j, glm::vec3& v);




}

#pragma region Std140 Serializations
// 1. Serialize the inner struct
inline void to_json(nlohmann::json& j, const Std430LightArray::Std430Light& light) {
	j = nlohmann::json{
		{"position", light.position},
		{"color", light.color},
		{"ambientLight", light.ambientLight}
		// Note: reserved1, reserved2, and reserved3 are omitted as they are padding
	};
}

// 2. Serialize the outer struct with the flexible array member
inline void to_json(nlohmann::json& j, const Std430LightArray& arr) {
	nlohmann::json lightsArray = nlohmann::json::array();

	for (unsigned i = 0; i < arr.lightCount; ++i) {
		lightsArray.push_back(arr.lights[i]);
	}

	j = nlohmann::json{
		{"lightCount", arr.lightCount},
		{"lights", lightsArray}
	};
}


#pragma endregion



