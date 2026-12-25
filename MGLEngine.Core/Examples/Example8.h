#pragma once

#include <MGLEngine.Shared/MGLEngine.h>
#include <MGLEngine.Shared/Mesh/OrthoBox3DN.h>
#include <MGLEngine.Shared/Shaders/ColorPalette.h>
#include <MGLEngine.Shared/Shaders/PBRLight/PBRLight.h>

void Example8(MGLEngine& engine)
{
	auto cube = OrthoBox3DN(1, 1, 1);
	auto cubeDraw = PBRLight(engine, cube, {
		ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,ColorPalette::Green,
		ColorPalette::Red,ColorPalette::Red,ColorPalette::Red,ColorPalette::Red,
		ColorPalette::Blue,ColorPalette::Blue,ColorPalette::Blue,ColorPalette::Blue,
		ColorPalette::Purple,ColorPalette::Purple,ColorPalette::Purple,ColorPalette::Purple,
		ColorPalette::Yellow,ColorPalette::Yellow,ColorPalette::Yellow,ColorPalette::Yellow,
		ColorPalette::Orange,ColorPalette::Orange,ColorPalette::Orange,ColorPalette::Orange
	}, {
		// (metallic, roughness): four vertices per face, matching the colors above.
		{ 0.0f, 0.2f }, { 0.0f, 0.2f }, { 0.0f, 0.2f }, { 0.0f, 0.2f },
		{ 0.0f, 0.8f }, { 0.0f, 0.8f }, { 0.0f, 0.8f }, { 0.0f, 0.8f },
		{ 0.5f, 0.2f }, { 0.5f, 0.2f }, { 0.5f, 0.2f }, { 0.5f, 0.2f },
		{ 0.5f, 0.8f }, { 0.5f, 0.8f }, { 0.5f, 0.8f }, { 0.5f, 0.8f },
		{ 1.0f, 0.2f }, { 1.0f, 0.2f }, { 1.0f, 0.2f }, { 1.0f, 0.2f },
		{ 1.0f, 0.8f }, { 1.0f, 0.8f }, { 1.0f, 0.8f }, { 1.0f, 0.8f }
	});
	engine.Scene().AddLight(PointLight{
		.pos = glm::vec3(0,0,0),
		// PBR uses inverse-square falloff, so compensate for the camera distance.
		.color = glm::vec3(120,120,120),
		.ambientStrength = 0.25,
		.positioning = LightPositioning::RELATIVE_TO_CAMERA
	});
	engine.Scene().SetAmbientLight(glm::vec3(0.01, 0.01, 0.01));

	engine.Run();
}
