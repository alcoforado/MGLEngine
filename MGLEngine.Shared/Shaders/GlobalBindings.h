#pragma once
#include <MGLEngine.Shared/Shaders/ShaderConfiguration.h>
#include <MGLEngine.Shared/Interfaces/GLID.h>

enum BindedTypeEnum {
	SAMPLER_2D, PUSH_CONSTANT, UBO, TEXTURE_ARRAY, SAMPLER_ARRAY
};



constexpr std::string to_string(BindedTypeEnum e)
{
	switch (e) {
	case SAMPLER_2D:
		return "Sampler2D";
	case PUSH_CONSTANT:
		return "PUSH_CONSTANT";
	default:
		return "Unknown";
	}
}

struct ResourceAssignments {
	int resourceId;

};

struct ShaderRef {
	std::string name;
	std::size_t index;
};

struct ResourceRef {
public:
	ResourceDeclaration config;
	GLID glId;
	size_t MetadataId;
	std::vector<ShaderRef> references;
	ResourceRef() {

	}
};





class  ResourceBindingBase {
public:
	std::string name;
	unsigned int binding;
	BindedTypeEnum type;
	
	GLID glId;


	std::vector<std::string> references; //information about shaders that use the variable. Excellent for debugging



	std::string ToString() const {
		auto result = std::format("(binding={}) {} {} referenced by ", binding, to_string(type), name);
		for (auto ref : references)
		{
			result += ref + ",";
		}
		result.back() = '.';
		return result;
	}
	virtual bool Compatible(ResourceBindingBase& b1) const
	{
		return name == b1.name && binding == b1.binding && type == b1.type;
	}
	virtual ~ResourceBindingBase() {}
};


class Sampler2DBinding : public ResourceBindingBase {
public:
	bool useAtlas;
	std::vector<ResourceRef> resources;
	virtual ~Sampler2DBinding() {}
};

class PushConstantBinding : public ResourceBindingBase {
public:
	size_t sizeOfDataType;
	size_t typeIndex;
	std::string shaderId;
	virtual ~PushConstantBinding() {}

	virtual bool Compatible(ResourceBindingBase& b1) const
	{
		if (ResourceBindingBase::Compatible(b1))
		{
			PushConstantBinding* pc = dynamic_cast<PushConstantBinding*>(&b1);
			return typeIndex == pc->typeIndex && shaderId == pc->shaderId;
		}
		return false;
	}
};


class UboBinding : public ResourceBindingBase {
public:
	size_t typeIndex;
	size_t sizeOfDataType;
	std::string shaderId;
	bool shared;
	ShaderStage stage;
	std::vector<std::byte> initValue;

	bool HasDynamicArray() const { return dynamicArrayElemSize >0; }
	size_t dynamicArraySize=0;
	size_t dynamicArrayElemTypeIndex=0;
	size_t dynamicArrayElemSize=0;

	size_t totalSize() const {
		return sizeOfDataType + dynamicArraySize * dynamicArrayElemSize;
	}

	virtual bool Compatible(ResourceBindingBase& b1) const
	{
		if (ResourceBindingBase::Compatible(b1))
		{
			if (!shared)
				return false;
			UboBinding* p1 = dynamic_cast<UboBinding*>(&b1);
			return typeIndex == p1->typeIndex && sizeOfDataType == p1->sizeOfDataType && p1->shaderId == shaderId;
		}
		return false;
	}

};

class SSBOBinding : public ResourceBindingBase {
public:
	size_t typeIndex;
	size_t sizeOfDataType;
	std::string shaderId;
	bool shared;
	ShaderStage stage;
	std::vector<std::byte> initValue;

	virtual bool Compatible(ResourceBindingBase& b1) const
	{
		if (ResourceBindingBase::Compatible(b1))
		{
			if (!shared)
				return false;
			SSBOBinding* p1 = dynamic_cast<SSBOBinding*>(&b1);
			return typeIndex == p1->typeIndex && sizeOfDataType == p1->sizeOfDataType && p1->shaderId == shaderId;
		}
		return false;
	}

};



struct ImageRef {
public:
	GLID glId;
	std::string filePath;
	std::vector<std::string> shaderReferences;
	ImageRef() {

	}
};
class TextureArrayBinding : public ResourceBindingBase{
	ShaderStage stage;
	std::vector<ImageRef> _images;
	std::map<std::string, size_t> file_id_map;
	public:
		TextureArrayBinding(const TextureArrayConfig& config)
		{
			stage = config.stage;
			binding = config.binding;
			name = config.name;
			type = BindedTypeEnum::TEXTURE_ARRAY;
		}

		size_t AddImage(std::string filePath,std::string shaderId)
		{
			if (file_id_map.contains(filePath))
			{
				return file_id_map[filePath];
			}
			ImageRef imgRef;
			imgRef.shaderReferences.push_back(shaderId);
			imgRef.filePath = filePath;
			_images.push_back(imgRef);
			return _images.size() - 1;
		}

		

		virtual ~TextureArrayBinding() {}
};

struct SamplerSettings {
	bool Repeat;
	bool operator == (const SamplerSettings& other) const 
	{
		return Repeat == other.Repeat;
	};
};
class SamplerArrayBinding : public ResourceBindingBase {
public:
	ShaderStage stage;
	std::vector<SamplerSettings> samplerSettings;
	
	SamplerArrayBinding(const SamplerArrayConfig& config)
	{
		stage = config.stage;
		binding = config.binding;
		name = config.name;
		type = BindedTypeEnum::TEXTURE_ARRAY;
	}

	size_t GetCreateSampler(SamplerSettings settings)
	{
		for (size_t i = 0; i < samplerSettings.size(); i++)
		{
			if (settings == samplerSettings[i])
				return i;
		};
		samplerSettings.push_back(settings);
		return samplerSettings.size() - 1;
	}

};


