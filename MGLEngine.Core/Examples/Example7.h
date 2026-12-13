#include <exception>
#include <iostream>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Mesh/OrthoRect2D.h>
#include <MGLEngine.Shared/Shaders/Color3D/VertexColor3D.h>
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
#include <MGLEngine.Shared/Shaders/PhongLight/PhongLight.h>
#include <MGLEngine.Shared/Mesh/OrthoBox3DN.h>

void Example7(MGLEngine& engine)
{
	
	auto planet = OrthoBox3D(glm::vec3(1.5,1.5,-0.5), 1,1,1);
		auto cube = OrthoBox3D(1, 1, 1);
		auto rectDraw = VertexColor3D(engine, cube,    { ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,ColorPalette::Red,ColorPalette::Red,ColorPalette::Red,ColorPalette::Red });
		auto rectDraw2 = VertexColor3D(engine, planet, { ColorPalette::Blue });

		engine.Run();
	



}
