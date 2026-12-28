#pragma once

#include <MGLEngine.Shared/common.h>
#include <MGLEngine.Shared/MGLEngine.h>
#include <MGLEngine.Shared/Interfaces/IMesh3D.h>
#include <glm/glm.hpp>




class PBRLightTexture : public IDrawingObject {
private:
	IMesh3DWithNormals& _mesh;
	std::vector<glm::vec2> _uvTex;
	std::vector<glm::vec2> _metallicRoughness;
	size_t ambedoTextureIndex;
	size_t samplerIndex;
public:
	// Colors and material pairs repeat independently across the mesh vertices.
	// Each material pair is (metallic, roughness), both in [0, 1].
	PBRLightTexture(MGLEngine& engine, IMesh3DWithNormals& mesh,
		 const std::vector<glm::vec2>& metallicRoughness, const std::vector<glm::vec2>& uvTex, std::string texturePath);

	uint32_t NVertices() override {
		return _mesh.NVertices();
	}

	uint32_t NIndices() override {
		return _mesh.NIndices();
	}

	void Draw(IDrawContext& context) override {
		_mesh.Draw(context);
	}



	void RenderData(RenderSerializationContext& context) override;
};
