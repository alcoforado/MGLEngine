#include "Scene.h"
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Shaders/BindingConstants.h>

#include <stddef.h>
void Scene::Initialize(ResourceManager& resMng)
{
	auto& tbl = *resMng.GetGlobalBindingsTable();
	isInitialized = true;
	if (tbl.HasUboBinding(UboBindingCollection::Lights.binding))
	{
		std::vector<std::byte> initValue;
		size_t size = offsetof(Std430LightArray, lights) + sizeof(Std430LightArray::Std430Light)*_lights.size();
		initValue.resize(size);
		Std430LightArray* p=reinterpret_cast<Std430LightArray*>(initValue.data());
		Std430LightArray ubo;
		ubo.lightCount = _lights.size();
		ubo.
		tbl.SetDynamicArrayInitialValue(UboBindingCollection::Lights.binding,initValue);
		

	}

		

}
