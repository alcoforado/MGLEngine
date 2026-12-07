#include "Scene.h"
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Shaders/BindingConstants.h>
#include <MGLEngine.Shared/MGLEngine.h>
#include <vector>
#include <stddef.h>
void Scene::Initialize(ResourceManager &resMngr, IMGLEvents &events)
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
				.color = glm::vec4(elem.color,1.0),
				.ambientLight = elem.ambientStrength
				});
			i++;
		}
		tbl.SetDynamicArrayInitialValue(UboBindingCollection::Lights.binding,ubo,v);
		
		
	}
	//Event Subscribing
	if (resMngr.GetGlobalBindingsTable()->HasUboBinding(UboBindingCollection::CameraTransform.binding))
	{
		events.OnCameraChange().Subscribe([&events,this](const Camera& cam) {
			events.GetCommandDispatcher().SetUbo(
				UboBindingCollection::CameraTransform.binding,
				Std140Mat4(cam.GetProjection())
			);
			for (unsigned i : this->_lightsMovingWithCameraIndices)
			{
				glm::vec4 pos = glm::vec4(_lights[i].pos + glm::vec3(cam.Pos()), 1.0);
				std::function<void(Std430LightArray::Std430Light*)> f= [pos](Std430LightArray::Std430Light* pLight)
				{
					pLight->position += pos;
				};
				/*events.GetCommandDispatcher().SetSSboDynamicArray(UboBindingCollection::Lights.binding, i, [pos](Std430LightArray::Std430Light* pLight)
				{
					pLight->position += pos;
				});*/

				events.GetCommandDispatcher().SetSSboDynamicArray(UboBindingCollection::Lights.binding, i, std::forward(f));
		
			}
		});
	}

	
		

}
