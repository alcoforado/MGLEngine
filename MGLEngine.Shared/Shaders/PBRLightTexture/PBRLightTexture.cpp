#include "PBRLightTexture.h"
#include "pbrTexture_frag.h"
#include "pbrTexture_vert.h"
#include <MGLEngine.Shared/Shaders/BindingConstants.h>

class PBRLightTextureShader : public IShader {
public:
	void Init(ShaderConfiguration& config) override
	{
		config.EnableCulling(true);
		config.DeclareVertexAttribute_FloatVec3("position3d", 0);
		config.DeclareVertexAttribute_FloatVec4("color", 1);
		config.DeclareVertexAttribute_FloatVec3("normal", 2);
		config.DeclareVertexAttribute_FloatVec2("metallicRoughness", 3);
		config.SetVerticeShader(pbrTexture_vert,sizeof(pbrTexture_vert));
		config.SetFragmentShader(pbrTexture_frag,sizeof(pbrTexture_vert));
		glm::mat4 m(1);
		config.DeclareUbo(BindingCollection::CameraTransform, Std140Mat4(m));
		config.DeclareUbo(BindingCollection::SceneInfo, Std140SceneInfo{ .pos = glm::vec4(0,0,0,1), .ambientLight = glm::vec4(0,0,0,0) });
		config.DeclareDynamicSSBO(BindingCollection::Lights);
		config.DeclareArrayOfTextures(BindingCollection::Textures);
		config.DeclareArrayOfSamplers(BindingCollection::Samplers)

	}
};

PBRLightTexture::PBRLightTexture(MGLEngine& engine, IMesh3DWithNormals& mesh,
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
	engine.AddShape<PBRLightTextureShader>(*this);
}

void PBRLightTexture::RenderData(RenderSerializationContext& context)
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
