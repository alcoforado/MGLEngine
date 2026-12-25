#include <exception>
#include <iostream>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Mesh/OrthoRect2D.h>
#include <MGLEngine.Shared/Shaders/Color2D/VertexColor2D.h>
#include <MGLEngine.Shared/Shaders/Texture2D/Sprite2D.h>
#include <MGLEngine.Shared/Shaders/TextBox/TextBox.h>
#include <MGLEngine.Shared/Utils/Exception.h>
#include <MGLEngine.Shared/AppBuilder.h>
#include <MGLEngine.Shared/Utils/glm_extensions.h>
#include <MGLEngine.Shared/Utils/math.h>
#include <MGLEngine.Shared/Shaders/BindingConstants.h>
#include <MGLEngine.Shared/Mesh/OrthoBox3D.h>
#include <MGLEngine.Shared/Shaders/Color3D/VertexColor3D.h>
#include <MGLEngine.Shared/Shaders/ColorPalette.h>
#include <MGLEngine.Core/Examples/Example6.h>
#include <MGLEngine.Core/Examples/Example7.h>
#include <MGLEngine.Core/Examples/Example8.h>
void Example4(MGLEngine& engine)
{
	auto rect = OrthoRect2D(glm::vec2(-1.0f, -0.5f), 0.5f, 0.5f);
	auto rect2 = OrthoRect2D(glm::vec2(0.0f, -0.5f), 0.5f, 0.5f);
	auto rectDraw = VertexColor2D(engine, rect, { glm::vec4(1,0,0,1),glm::vec4(0,1,0,1),glm::vec4(0,1,0,1) });
	auto rectDraw2 = VertexColor2D(engine, rect2, { glm::vec4(1,1,0,1),glm::vec4(1,1,0,1),glm::vec4(1,0,1,1),glm::vec4(1,0,0,1) });
	engine.OnFrameTick().Subscribe([&engine](const TickEvent& event) {
		auto m = glm::mat2(1.0f);
		int subdivisions = 3600;
		const float  rate = static_cast<float>(2 * M_PI / subdivisions);
		float rad = (event.tick % subdivisions) * rate;
		engine.GetCommandDispatcher().SetUbo(
			Bindings::COLOR2D_MATRIX,
			Std140Mat2(GLMExtensions::RotateMat2(rad)));
	});
	engine.Run();
}

 

void Example5(MGLEngine& engine)
{
	auto cube = OrthoBox3D(1,1,1);
	auto rectDraw = VertexColor3D(engine, cube, {ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,ColorPalette::Red,ColorPalette::Red,ColorPalette::Red,ColorPalette::Red});
	
	engine.Run();
}


void Example1(MGLEngine& engine)
{
	auto rect = OrthoRect2D(glm::vec2(-1.0f, -0.5f), 0.5f, 0.5f);
	auto rect2 = OrthoRect2D(glm::vec2(0.0f, -0.5f), 0.5f, 0.5f);
	auto rectDraw = VertexColor2D(engine, rect, { glm::vec4(1,0,0,1),glm::vec4(0,1,0,1),glm::vec4(0,1,0,1) });
	auto rectDraw2 = VertexColor2D(engine, rect2, { glm::vec4(1,1,0,1),glm::vec4(1,1,0,1),glm::vec4(1,0,1,1),glm::vec4(1,0,0,1) });
	engine.Run();
}

void Example2(MGLEngine& engine)
{
	auto sprite = Sprite2D(engine, glm::vec2(-1.0f, -1.0f), 2.0f, 2.0f, "texture.jpg");
	engine.Run();
}

void Example3(MGLEngine& engine)
{
	auto box = TextBox(engine, glm::vec2(-0.75f, 0.0f), "Hotel California", "fonts/RobotoMono-Medium.ttf", 56);
	engine.Run();
}




int main()
{
	try {
		AppBuilder app;

		app.WindowConfig([](IWindowOptions& options) {
			options.SetSize(800, 800);
			options.SetTitle("MGLEngine Test App");
			});
		app.AppConfig([](AppConfiguration& config) {
			config.EnableDebugLayer(true);
			config.EnableVSync(true);
			config.SetDoubleBuffer();
			config.SetVersion(4, 1, 0);
			config.ImagesRoot("./assets");
			config.SetCameraPosition({ 4,0,0 }, { 0,0,0 }, { 0,0,1 });
		});

		auto pEngine = app.Init();

		Example8(*pEngine);


	}
	catch (std::exception& e)
	{
		std::cout << "Error: " << e.what();
	}
	catch (Exception e)
	{
		std::cout << "Fatal Error:  " << e.getError();
	}
}

