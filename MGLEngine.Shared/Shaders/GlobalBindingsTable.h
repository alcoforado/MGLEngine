#pragma once
#include <vector>
#include <string>
#include <map>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Interfaces/ShapeRegistrationConfig.h>
#include <MGLEngine.Shared/Shaders/ShaderConfiguration.h>
#include "GlobalBindings.h"





struct GlobalIndex {
	size_t index;
	BindedTypeEnum type;

	bool IsSampler() {
		return type == BindedTypeEnum::SAMPLER_2D;
	}
};

class GlobalBindingsTable
{
private:
	bool CheckCollisionAndThrowErrorIfIncompatible(ResourceBindingBase& bd1);
	ResourceBindingBase& _GetResourceBinding(GlobalIndex index);


	std::map<std::string, GlobalIndex> _name_index;
	std::map<unsigned int, GlobalIndex> _binding_index;
	std::vector<Sampler2DBinding> _vSampler2DBindings;
	std::vector<PushConstantBinding> _vPushConstants;
	std::vector<UboBinding> _vUbos;
	std::vector<TextureArrayBinding> _vTextureArrays;
	std::vector<SamplerArrayBinding> _vSamplerArrays;
	const ResourceBindingBase& GetResourceBinding(GlobalIndex index);
	
public:
	const ResourceBindingBase& GetResourceBinding(GlobalIndex index) const;
	void AddSampler2D(unsigned binding, std::string name,std::string shaderReference);
	void AddPushConstant(PushConstantConfig& cnst,std::string shaderName);
	void AddUbo(const UboConfig& ubo, std::string shaderName);
	void AddTextureArray(const TextureArrayConfig& texArray    , std::string shaderName);
	void AddSamplerArray(const SamplerArrayConfig& samplerArray, std::string shaderName);

	void AssignImageResource(std::string bindName, const ResourceDeclaration& config,ShaderRef& sourceReference);
	GlobalIndex GetResourceByName(std::string name)   { return _name_index[name]; }
	size_t NBindings() const { return _name_index.size(); }
	std::vector<Sampler2DBinding>& GetSampler2DBindings()  {
		return _vSampler2DBindings;
	}
	const Sampler2DBinding& GetSampler(std::string name);
	SamplerArrayBinding& GetSamplerArray(unsigned bindingIndex);
	std::vector<TextureArrayBinding> GetTextureArrays() {return _vTextureArrays; }
	std::vector<UboBinding>& GetUboBindings() { return _vUbos; }
	const UboBinding& GetUboBinding(unsigned int binding) const;
	TextureArrayBinding& GetTextureArray(unsigned int binding);
	bool ValidatePushConstant(std::string shaderId, std::string varName, size_t typeIndex, size_t sizeofT);
	bool HasUboBinding(unsigned binding);

	
	size_t CountSSBO();


	template<typename TArray, typename TElement>
	void SetDynamicArrayInitialValue(unsigned int binding, TArray& array, std::vector<TElement>& elems)
	{
		auto it = _binding_index.find(binding);
		eassert(it != _binding_index.end(), std::format("Binding {} not found", binding));
		eassert(it->second.type == BindedTypeEnum::UBO, std::format("Binding {} is not a UBO", binding));
		UboBinding& ubo = _vUbos[it->second.index];

		eassert(ubo.HasDynamicArray(), "Ubo not created as a dynamic buffer");
		eassert(ubo.typeIndex == typeid(TArray).hash_code(), "Incompatible types why initializing ssbo");
		eassert(ubo.dynamicArrayElemTypeIndex == typeid(TElement).hash_code(), "Incompatible array element type why initializing ssbo");
		ubo.dynamicArraySize = elems.size();
		ubo.initValue.resize(sizeof(TArray) + sizeof(TElement) * elems.size());

		memcpy(ubo.initValue.data(), &array, sizeof(TArray));
		memcpy(ubo.initValue.data() + sizeof(TArray), elems.data(), sizeof(TElement) * elems.size());
	}
	
};
