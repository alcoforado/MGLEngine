#include "PBRLight.h"
#include "pbr_frag.h"
#include "pbr_vert.h"
#include <MGLEngine.Shared/Shaders/BindingConstants.h>

class PBRLightShader : public IShader {
public:
	void Init(ShaderConfiguration& config) override
	{
		config.EnableCulling(true);
		config.DeclareVertexAttribute_FloatVec3("position3d", 0);
		config.DeclareVertexAttribute_FloatVec4("color", 1);
		config.DeclareVertexAttribute_FloatVec3("normal", 2);
		config.DeclareVertexAttribute_FloatVec2("metallicRoughness", 3);
		config.SetVerticeShader(pbr_vert, sizeof(pbr_vert));
		config.SetFragmentShader(pbr_frag, sizeof(pbr_frag));
		glm::mat4 m(1);
		config.DeclareUbo(UboBindingCollection::CameraTransform, Std140Mat4(m));
		config.DeclareUbo(UboBindingCollection::SceneInfo, Std140SceneInfo{ .pos = glm::vec4(0,0,0,1), .ambientLight = glm::vec4(0,0,0,0) });
		config.DeclareDynamicSSBO(UboBindingCollection::Lights);
	}
};

PBRLight::PBRLight(MGLEngine& engine, IMesh3DWithNormals& mesh,
	const std::vector<glm::vec4>& colors, const std::vector<glm::vec2>& metallicRoughness)
	:_mesh(mesh), _colors(colors), _metallicRoughness(metallicRoughness)
{
	eassert(!_colors.empty(), "PBRLight requires at least one color");
	eassert(!_metallicRoughness.empty(), "PBRLight requires at least one metallic/roughness pair");
	for (const auto& material : _metallicRoughness)
	{
		eassert(material.x >= 0.0f && material.x <= 1.0f, "Metallic must be in [0, 1]");
		eassert(material.y >= 0.0f && material.y <= 1.0f, "Roughness must be in [0, 1]");
	}
	engine.AddShape<PBRLightShader>(*this);
}

void PBRLight::RenderData(RenderSerializationContext& context)
{
	auto& colorStream = context.GetVerticeAttribute("color");
	auto& posStream = context.GetVerticeAttribute("position3d");
	auto& normalStream = context.GetVerticeAttribute("normal");
	auto& materialStream = context.GetVerticeAttribute("metallicRoughness");
	auto& indexStream = context.GetIndicesStream();
	_mesh.RenderMesh(posStream, indexStream, normalStream);

	auto nVertices = _mesh.NVertices();
	for (uint32_t i = 0; i < nVertices; i++)
	{
		colorStream << _colors[i % _colors.size()];
		materialStream << _metallicRoughness[i % _metallicRoughness.size()];
	}
}
