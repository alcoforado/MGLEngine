#include "ShapeRegistrationConfig.h"
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Shaders/ShaderConfiguration.h>

size_t ShapeRegistrationConfig::GetCreateTextureInArray(std::string imagePath)
{
	eassert(_shaderContext.GetConfiguration().textureArrays.size()>0,"Shader does not contain a texture array")
	auto array = _shaderContext.GetConfiguration().textureArrays[0];
	TextureArrayBinding &arrayBinding =   _resManager.GetGlobalBindingsTable()->GetTextureArray(array.binding);
	return arrayBinding.AddImage(imagePath,_shaderContext.GetName());
}

size_t ShapeRegistrationConfig::GetCreateSamplerInArray(SamplerSettings sampler)
{
	eassert(_shaderContext.GetConfiguration().samplerArrays.size() > 0, "Shader does not contain a sampler array")

	auto bindingIndex = _shaderContext.GetConfiguration().samplerArrays[0].binding;
	SamplerArrayBinding& samplerArrayBinding = _resManager.GetGlobalBindingsTable()->GetSamplerArray(bindingIndex);
	return samplerArrayBinding.GetCreateSampler(sampler);
}
