#include "Scene.h"
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Shaders/BindingConstants.h>
#include <MGLEngine.Shared/MGLEngine.h>
#include <vector>
#include <stddef.h>
void Scene::Initialize(ResourceManager &resMngr)
{
	auto& tbl = *resMngr.GetGlobalBindingsTable();
	isInitialized = true;
	if (tbl.HasUboBinding(UboBindingCollection::Lights.binding))
	{

		Std430LightArray ubo;
		ubo.lightCount = _lights.size();

		std::vector<typename Std430LightArray::Std430Light> v;
		v.reserve(_lights.size());
		unsigned i = 0;
		for (auto& elem : _lights)
		{
			if (elem.positioning == LightPositioning::RELATIVE_TO_CAMERA)
				_lightsMovingWithCameraIndices.push_back(i);
			v.push_back(Std430LightArray::Std430Light{
				.position = glm::vec4(elem.pos,1.0),
				.color = glm::vec4(elem.color,1.0)
				});
			i++;
		}
		tbl.SetDynamicArrayInitialValue(UboBindingCollection::Lights.binding, ubo, v);
	}
		
	
		
}
	

void Scene::SetAmbientLight(glm::vec3 ambientLight)
{
	_ambientLight = ambientLight;
	if (isInitialized)
	{
		_events.GetCommandDispatcher().SetUbo<Std140SceneInfo>(UboBindingCollection::SceneInfo.binding, [this](Std140SceneInfo* p) {
			p->ambientLight = glm::vec4(this->_ambientLight,1.0);
		});
	}

}

void Scene::WiringEvents(ResourceManager& resMngr)
{
	//Event Subscribing
	eassert(isInitialized, "Scene not initialzied yet");
	auto& tbl = *resMngr.GetGlobalBindingsTable();
	if (tbl.HasUboBinding(UboBindingCollection::Lights.binding))
	{

		if (resMngr.GetGlobalBindingsTable()->HasUboBinding(UboBindingCollection::CameraTransform.binding))
		{
			_events.OnCameraChange().Subscribe([this](const Camera& cam) {

				for (unsigned i : this->_lightsMovingWithCameraIndices)
				{
					glm::vec4 pos = glm::vec4(_lights[i].pos + glm::vec3(cam.Pos()), 1.0);

					this->_events.GetCommandDispatcher().SetSSboDynamicArray<Std430LightArray::Std430Light>(UboBindingCollection::Lights.binding, i, [pos](Std430LightArray::Std430Light* pLight)
					{
						pLight->position = pos;
					});

				}
			});
		}
	}
	if (tbl.HasUboBinding(UboBindingCollection::SceneInfo.binding))
	{
		SetAmbientLight(_ambientLight);
	}

}
	
		


