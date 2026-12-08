#pragma once
#include <MGLEngine.Shared/Shaders/ShaderConfiguration.h>
#include <MGLEngine.Shared/Interfaces/GLID.h>

enum BindedTypeEnum {
	SAMPLER_2D, PUSH_CONSTANT, UBO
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


