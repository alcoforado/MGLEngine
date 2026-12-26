#pragma once
#include  <MGLEngine.Shared/Shaders/FieldType.h>
#include <queue>
#include <string>
#include <typeinfo>
#include <typeindex>
#include <cstdlib>
#include <concepts>
#include <cstring>
#include <type_traits>
#include <MGLEngine.Shared/Shaders/Std140Types.h>
#include <MGLEngine.Shared/Shaders/Std430Types.h>


struct ShaderByteCode {
	const uint32_t* byteCode;
	uint32_t size;
	ShaderByteCode() {
		byteCode = nullptr;
		size = 0;
	}
};

struct VertexAttributeDeclaration {
	std::string name;
	uint32_t location;
	FieldType type;
};

enum SamplerAssignmentStrategy {
	ONE_TEXTURE_ASSIGNMENT,
	MERGE_TEXTURES_INTO_ATLAS
};
enum ShaderStage {
	VERTEX_STAGE,
	FRAGMENT_STAGE,
	VERTEX_FRAGMENT_STAGE
};

struct TextureSamplerConfig {
	std::string name;
	unsigned int binding;
	SamplerAssignmentStrategy strategy;
};



struct PushConstantConfig {
	std::string name;
	size_t typeIndex;
	size_t size;
	uint32_t binding;
	ShaderStage stage;
	bool Defined() {
		return !name.empty();
	}
	bool Validate(std::string name, size_t typeIndex, size_t size)
	{
		return this->name == name && this->typeIndex == typeIndex && this->size == size;
	}

};

enum FrequencyUsage {
	PER_OBJECT,
	PER_FRAME,
	ONCE
};

template<typename T>
struct StaticUboConfig
{
	using  DataType = T;
	uint32_t binding;
	const char* name;
	FrequencyUsage frequency;
	ShaderStage stage;
};
struct Unspecified {};

template<typename T, typename ArrayElemType>
struct StaticSSBOConfig
{
	uint32_t binding;
	const char* name;
	FrequencyUsage frequency;
	ShaderStage stage;
};






struct UboConfig {
	std::string name;
	FrequencyUsage usage;
	uint32_t binding;
	size_t typeIndex;
	size_t sizeofType;//size of the buffer type, no dynamic buffer included, it is dynamic.
	ShaderStage stage;

	size_t dynamicArraySize = 0;
	size_t dynamicArrayElemTypeIndex = 0;
	size_t dynamicArrayElemSize = 0;

	std::vector<std::byte> initValue;

};

struct TextureArrayConfig {
	unsigned binding;
	std::string name;
	ShaderStage stage;
};

struct SamplerArrayConfig
{
	unsigned binding;
	std::string name;
	ShaderStage stage;
};

struct WindowDimensions {
	uint32_t height;
	uint32_t width;
};


class ShaderConfiguration {

public: //data

	ShaderByteCode verticeShader;
	ShaderByteCode fragmentShader;
	std::vector<VertexAttributeDeclaration> vertexAttributes;
	std::vector<TextureSamplerConfig> samplers;
	std::vector<TextureArrayConfig> textureArrays;
	std::vector<SamplerArrayConfig> samplerArrays;

	std::vector<UboConfig> ubos;

	PushConstantConfig pushConstant;
	std::string name;
	bool enableCulling = true;
	bool enableDepth = false;
public: // s for IShaderConfiguration 
	ShaderConfiguration() {}

	// Disable for geometry that should be visible from either side.
	ShaderConfiguration& EnableCulling(bool enabled)
	{
		enableCulling = enabled;
		return *this;
	}

	ShaderConfiguration& SetName(std::string name)
	{
		this->name = name;
		return *this;
	}

	ShaderConfiguration& SetVerticeShader(const uint32_t* bytecode, uint32_t size)
	{
		verticeShader.byteCode = bytecode;
		verticeShader.size = size;
		return *this;
	}
	ShaderConfiguration& SetFragmentShader(const uint32_t* bytecode, uint32_t size)
	{
		fragmentShader.byteCode = bytecode;
		fragmentShader.size = size;
		return *this;
	}

	ShaderConfiguration& EnableDepth() {
		enableDepth = true;
		return *this;
	}

	template<typename T>
	ShaderConfiguration& DeclareMappedUbo(std::string name, FrequencyUsage frequency, uint32_t binding, ShaderStage stage)
	{
		static_assert(std::derived_from<T, std140> || std::derived_from<T, std430>, "UBO types must publicly inherit from std140 and explicitly match the shader layout.");
		static_assert(!std::is_same_v<T, std140>, "Use a concrete std140 data type, not the marker itself.");
		static_assert(std::is_trivially_copyable<T>::value, "Initializable type must be Trivially Copyable to use with DeclareMappedUbo!");
		static_assert(std::is_standard_layout_v<T>, "UBO types must have a standard layout.");

		ubos.push_back(UboConfig{
		   .name = name,
		   .usage = frequency,
		   .binding = binding,
		   .typeIndex = typeid(T).hash_code(),
		   .sizeofType = sizeof(T),
		   .stage = stage,
		   .dynamicArraySize = 0,
		   .dynamicArrayElemTypeIndex = 0,
		   .dynamicArrayElemSize = 0
			});
		return *this;
	}

	template<typename T>
	ShaderConfiguration& DeclareMappedUbo(std::string name, FrequencyUsage frequency, uint32_t binding, ShaderStage stage, T initValue)
	{
		DeclareMappedUbo<T>(name, frequency, binding, stage);


		auto& buffer = ubos.back().initValue;
		buffer.resize(sizeof(T), std::byte{ 0 });
		std::memcpy(buffer.data(), &initValue, sizeof(T));
		return *this;
	}

	template<typename T>
	ShaderConfiguration& DeclareUbo(StaticUboConfig<T>& uboConfig, T initValue)
	{
		return DeclareMappedUbo<T>(uboConfig.name, uboConfig.frequency, uboConfig.binding, uboConfig.stage, initValue);
	}

	template<typename T>
	ShaderConfiguration& DeclareUbo(StaticUboConfig<T>& uboConfig)
	{
		return DeclareMappedUbo<T>(uboConfig.name, uboConfig.frequency, uboConfig.binding, uboConfig.stage);
	}

	template<typename T, typename ArrayElemType>
	ShaderConfiguration& DeclareDynamicSSBO(StaticSSBOConfig<T, ArrayElemType> config)
	{
		static_assert(std::derived_from<T, std140> || std::derived_from<T, std430>, "UBO types must publicly inherit from std140 and explicitly match the shader layout.");
		UboConfig ubo;
		ubo.name = config.name;
		ubo.usage = config.frequency;
		ubo.binding = config.binding;
		ubo.typeIndex = typeid(T).hash_code();
		ubo.sizeofType = sizeof(T);
		ubo.stage = config.stage;
		ubo.dynamicArraySize = 0;
		ubo.dynamicArrayElemTypeIndex = typeid(ArrayElemType).hash_code();
		ubo.dynamicArrayElemSize = sizeof(ArrayElemType);
		
		this->ubos.push_back(ubo);
		return *this;
	}

	ShaderConfiguration& DeclareTextureSampler(std::string name, unsigned int binding, SamplerAssignmentStrategy strategy)
	{
		TextureSamplerConfig config = TextureSamplerConfig{
			.name = name,
			.binding = binding,
			.strategy = strategy
		};
		samplers.push_back(config);
		return *this;

	}

	template<typename T>
	ShaderConfiguration& DeclarePushConstant(std::string name, unsigned int binding, ShaderStage stage)
	{
		std::type_index typeIndex(typeid(T));
		pushConstant = PushConstantConfig{
			.name = name,
			.typeIndex = typeid(T).hash_code(),
			.size = sizeof(T),
			.binding = binding,
			.stage = stage
		};
		return *this;

	}

	ShaderConfiguration& DeclareTextureArray(TextureArrayConfig &texConfig)
	{
		textureArrays.push_back(texConfig);
		return *this;
	}

	ShaderConfiguration& DeclareTextureArray(SamplerArrayConfig& samplersConfig)
	{
		samplerArrays.push_back(samplersConfig);
		return *this;
	}

	WindowDimensions GetWindowSize();






	ShaderConfiguration& DeclareVertexAttribute_FloatVec4(std::string name, uint32_t location)
	{
		VertexAttributeDeclaration attr = {
			.name = name,
			.location = location,
			.type = TYPE_VEC_FLOAT_4
		};
		vertexAttributes.push_back(attr);
		return *this;
	}

	ShaderConfiguration& DeclareVertexAttribute_FloatVec3(std::string name, uint32_t location)
	{
		VertexAttributeDeclaration attr = {
			.name = name,
			.location = location,
			.type = TYPE_VEC_FLOAT_3
		};
		vertexAttributes.push_back(attr);
		return *this;
	}


	ShaderConfiguration& DeclareVertexAttribute_FloatVec2(std::string name, uint32_t location)
	{
		VertexAttributeDeclaration attr = {
			.name = name,
			.location = location,
			.type = TYPE_VEC_FLOAT_2
		};
		vertexAttributes.push_back(attr);
		return *this;
	}

};
