#pragma once
#include <MGLEngine.Shared/Interfaces/IDrawingObject.h>
#include <concepts>
#include <memory>
#include <string>
#include <MGLEngine.Shared/Interfaces/IShader.h>
#include <MGLEngine.Shared/Interfaces/TextureHandler.h>
#include <MGLEngine.Shared/Interfaces/ShapeRegistrationConfig.h>
#include <MGLEngine.Shared/Shaders/ShaderContext.h>
#include <MGLEngine.Shared/Interfaces/AppConfiguration.h>
#include <MGLEngine.Shared/Interfaces/IWindowOptions.h>
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Events/FrameTickSource.h>
#include <MGLEngine.Shared/Window/MWindow.h>
#include <MGLEngine.Shared/Scene/Light.h>
#include <MGLEngine.Shared/Scene/Scene.h>

#include <typeindex>
#include <typeinfo>
#include <memory>
#include <MGLEngine.Shared/CommandQueue/CommandQueue.h>

#include "Scene/Camera.h"
#include "Scene/CameraInputMapping.h"
#include "Events/KeyboardSource.h"
#include "Events/IMGLEvents.h"

class MWindow;

class MGLEngine : public IMGLEvents {
	protected:
		virtual bool IsShaderRegistered(const std::type_index shaderType);
		virtual ShaderContext& GetShaderContext(const std::type_index shaderType);
	private:
		s_ptr<MWindow> _pWindow = nullptr;
		MGLEngine(const MGLEngine& eng);
		s_ptr<MGLContainer> _pMGLContainer = nullptr;
		AppConfiguration _appConfig;
		std::map<std::type_index, size_t> _shadersIndex;
		std::vector<ShaderContext> _shaders;
		
		IGraphicLibrary& _gl;
		ResourceManager _resourceManager;
		CommandDispatcher _commandQueue;
		std::map<std::string, GLID> _resourcesCache;

		
		//Global Scene
		Camera _camera;
		s_ptr<CameraInputMapping> _pCamInputMapping;
		Scene _scene;
		FrameTickSource frameTickEmitter;
		

	private: //functions	
		void LoadShaders();
		void WiringEvents();

	public:
		MGLEngine(WindowOptions& wOptions, AppConfiguration& appConfig);
		~MGLEngine();

		//Event Subscribing
		FrameTickSource::Observable& OnFrameTick() override { return frameTickEmitter; }
		IObservable<Camera>& OnCameraChange() override  { return _camera.GetEmitter(); }
		IObservable<KeyboardEvent>& OnKeyboardPress() override  { return _pWindow->OnKeyPress(); }
		CommandDispatcher& GetCommandDispatcher() override { return _commandQueue; }


		Scene& Scene() { return _scene; }

		//Register Shape in a Shader
		template<std::default_initializable ShaderType>
		void AddShape(IDrawingObject& shape, const std::function<void(ShapeRegistrationConfig&)>& f) {
			std::type_index typeIndex(typeid(ShaderType));
			if (!this->IsShaderRegistered(typeIndex))
			{
				auto pShader = std::make_unique<ShaderType>();
				ShaderConfiguration options = {};
				pShader->Init(options);
				if (options.name.empty())
				{
					options.name = typeid(*pShader).name();
				}
				ShaderContext ctx(_shaders.size(),options);
				this->_shadersIndex[typeIndex] = _shaders.size();
				this->_shaders.push_back(ctx);
				this->_resourceManager.RegisterShaderBindings(ctx);
				
			}
			auto config = ShapeRegistrationConfig(this->_resourceManager,this->GetShaderContext(typeIndex));
			f(config);
			auto& ctx = _shaders[_shadersIndex[typeIndex]];
			ctx.AddShape(&shape, config);
		};

		template<std::default_initializable ShaderType>
		void AddShape(IDrawingObject& shape) {
			this->AddShape<ShaderType>(shape, [](ShapeRegistrationConfig& c) {});
		};
		
		//Camera& GetCamera() { return _camera; }
		

		void Run();

		
};

