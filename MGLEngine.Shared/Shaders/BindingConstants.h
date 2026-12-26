#pragma once
#include "Std140Types.h"
#include <MGLEngine.Shared/Shaders/ShaderConfiguration.h>
enum Bindings {

COLOR2D_MATRIX=6,
CAMERA_TRANSFORM=7


};



class BindingCollection
{
public:
	static inline  StaticUboConfig<Std140Mat2> Mat2Transform = {
		.binding = 6,
		.name = "Transform2D",
		.frequency = FrequencyUsage::PER_FRAME,
		.stage = ShaderStage::VERTEX_STAGE
	};

	static inline  StaticUboConfig<Std140Mat4> CameraTransform = {
		.binding = 7,
		.name = "CameraTransform",
		.frequency = FrequencyUsage::PER_FRAME,
		.stage = ShaderStage::VERTEX_STAGE

	};

	static inline  StaticUboConfig<Std140SceneInfo> SceneInfo = {
		.binding = 8,
		.name = "SceneInfo",
		.frequency = FrequencyUsage::PER_FRAME,
		.stage = ShaderStage::FRAGMENT_STAGE
	};

	static inline  StaticSSBOConfig<Std430LightArray, Std430LightArray::Std430Light> Lights = {
		.binding =9,
		.name = "Lights",
		.frequency = FrequencyUsage::PER_FRAME,
		.stage = ShaderStage::VERTEX_FRAGMENT_STAGE
	};

	static inline  TextureArrayConfig Textures = {
		.binding = 10,
		.name = "Textures",
		.stage = ShaderStage::VERTEX_FRAGMENT_STAGE
	};

	static inline SamplerArrayConfig SamplerAssignmentStrategy = {
		.binding = 11,
		.name = "Samplers",
		.frequency = FrequencyUsage::PER_FRAME,
		.stage = ShaderStage::VERTEX_FRAGMENT_STAGE
	}


};




