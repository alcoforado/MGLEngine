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
		config.DeclareVertexAttribute_FloatVec2("uvTex", 3);
		config.DeclareVertexAttribute_FloatVec3("normal", 2);
		config.DeclareVertexAttribute_FloatVec2("metallicRoughness", 3);
		config.SetVerticeShader(pbrTexture_vert,sizeof(pbrTexture_vert));
		config.SetFragmentShader(pbrTexture_frag,sizeof(pbrTexture_vert));
		glm::mat4 m(1);
		config.DeclareUbo(BindingCollection::CameraTransform, Std140Mat4(m));
		config.DeclareUbo(BindingCollection::SceneInfo, Std140SceneInfo{ .pos = glm::vec4(0,0,0,1), .ambientLight = glm::vec4(0,0,0,0) });
		config.DeclareDynamicSSBO(BindingCollection::Lights);
		config.DeclareTextureArray(BindingCollection::Textures);
		config.DeclareSamplerArray(BindingCollection::Samplers);

	}
};

PBRLightTexture::PBRLightTexture(MGLEngine& engine, IMesh3DWithNormals& mesh,
	 const std::vector<glm::vec2>& metallicRoughness, const std::vector<glm::vec2>& uvTex,std::string texturePath)
	:_mesh(mesh), _metallicRoughness(metallicRoughness),_uvTex(uvTex)
{
	eassert(_uvTex.size() == mesh.NVertices(), "PBRLight requires a tex coordinate for every vertice");
	eassert(!_metallicRoughness.empty(), "PBRLight requires at least one metallic/roughness pair");
	for (const auto& material : _metallicRoughness)
	{
		eassert(material.x >= 0.0f && material.x <= 1.0f, "Metallic must be in [0, 1]");
		eassert(material.y >= 0.0f && material.y <= 1.0f, "Roughness must be in [0, 1]");
	}
	engine.AddShape<PBRLightTextureShader>(*this,[this,texturePath](ShapeRegistrationConfig c){
		this->ambedoTextureIndex = c.GetCreateTextureInArray(texturePath);
		this->samplerIndex = c.GetCreateSamplerInArray(SamplerSettings{
			.Repeat = true
		});
		
	});
}

void PBRLightTexture::RenderData(RenderSerializationContext& context)
{
	auto& texStream = context.GetVerticeAttribute("uvTex");
	auto& posStream = context.GetVerticeAttribute("position3d");
	auto& normalStream = context.GetVerticeAttribute("normal");
	auto& materialStream = context.GetVerticeAttribute("metallicRoughness");
	auto& indexStream = context.GetIndicesStream();
	_mesh.RenderMesh(posStream, indexStream, normalStream);

	auto nVertices = _mesh.NVertices();
	for (uint32_t i = 0; i < nVertices; i++)
	{
		texStream << _uvTex[i % _uvTex.size()];
		materialStream << _metallicRoughness[i % _metallicRoughness.size()];
	}
}
