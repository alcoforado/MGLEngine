#include "MGLEngine.h"
#include <MGLEngine.Shared/Utils/pointers.h>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Vulkan/VulkanEngineContainer.h>
#include<MGLEngine.Shared/Resources/ImageLoader.h>
#include <MGLEngine.Shared/Window/MWindow.h>
#include "Shaders/BindingConstants.h"

MGLEngine::MGLEngine(WindowOptions& wOptions, AppConfiguration& appConfig)
	:_appConfig(appConfig),
	_pWindow(s_new<MWindow>(wOptions)),
	_gl(*VulkanEngineContainer::GetLibrary(_pWindow, appConfig)),
	_resourceManager(_gl,appConfig.AssetsRootPath),
	_commandQueue(_resourceManager),
	_scene(*this)
{
	std::cout << "Use Count " <<  _pWindow.use_count() << std::endl;
	_pMGLContainer = s_new<MGLContainer>(&(*_pWindow), &_resourceManager);
}

MGLEngine::~MGLEngine()
{
	std::cout << "Use Count " << _pWindow.use_count() << std::endl;
	delete &_gl;
	std::cout << "Use Count " << _pWindow.use_count() << std::endl;
}

void MGLEngine::WiringEvents()
{
	if (_resourceManager.GetGlobalBindingsTable()->HasUboBinding(BindingCollection::SceneInfo.binding))
	{
		OnCameraChange().Subscribe([this](const Camera& cam) {
			GetCommandDispatcher().SetUbo<Std140SceneInfo>(
				BindingCollection::SceneInfo.binding, [pos=cam.Pos()](Std140SceneInfo* p) {
					p->pos = glm::vec4(pos,1.0);
				}
			);
		});
	}
	
	if (_resourceManager.GetGlobalBindingsTable()->HasUboBinding(BindingCollection::CameraTransform.binding))
	{
		OnCameraChange().Subscribe([this](const Camera& cam) {
			GetCommandDispatcher().SetUbo(
				BindingCollection::CameraTransform.binding,
				Std140Mat4(cam.GetProjection())
			);
		});
		//Initialize Camera
		this->_camera.SetCamera(_appConfig._pos, _appConfig._lookAt, _appConfig._up);
		this->_pCamInputMapping = s_new<CameraInputMapping>(_camera, this->OnKeyboardPress(), this->OnFrameTick());
	}
	
	


}

void MGLEngine::Run()
{
	this->LoadShaders();
	
	

	

	auto glfwWindow = _pWindow->GLFWHandler();


	while (!_pWindow->ShouldClose())
	{
		_pWindow->PollEvents();
		this->frameTickEmitter.Emit();
		_gl.Draw(_shaders, *_pMGLContainer,_commandQueue.GetCommandQueues());
		_commandQueue.ClearQueue();
		//auto p=_resourceManager.GetUboData<Std430LightArray>(9);
		//std::cout << std::format("<{} {} {}>",p->lights[0].color.x, p->lights[0].color.y, p->lights[0].color.z) << std::endl;

	}

}




bool MGLEngine::IsShaderRegistered(const std::type_index shaderType)
{
	return _shadersIndex.find(shaderType) != _shadersIndex.end();
}

ShaderContext& MGLEngine::GetShaderContext(const std::type_index shaderType)
{
	return _shaders[_shadersIndex[shaderType]];
}

void MGLEngine::LoadShaders()
{
	
	for (auto& shader : _shaders)
	{
		
		_resourceManager.RegisterShapeResources(shader);
	}

	

	//light initialization basically
	_scene.Initialize(_resourceManager);
	
	//Wiring Events
	_resourceManager.LoadAllResources();
	_scene.WiringEvents(_resourceManager);
	WiringEvents();
	

	_gl.LoadShaders(_shaders, *_pMGLContainer);
}






 