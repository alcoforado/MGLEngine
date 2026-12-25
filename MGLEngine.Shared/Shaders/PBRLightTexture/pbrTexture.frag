#version 450
#extension GL_GOOGLE_include_directive : require

#include "../Shared/sceneLighting.glsl"
#include "../Shared/pbrLighting.glsl"
#include "../Shared/toneMapping.glsl"




#extension GL_EXT_nonuniform_qualifier : require

layout(set = 0, binding = 10) uniform texture2D uTextures[];
layout(set = 0, binding = 11) uniform sampler   uSamplers[];



layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec3 fragPos;
layout(location = 3) in vec2 fragMetallicRoughness;
layout(location = 0) out vec4 outColor;

void main() {
    
    vec3 lightVector=vec3(0,0,0);
    for (uint i=0;i<lightCount; ++i)
    {
        lightVector+=pbrLight(
        fragPos,
        fragNormal,
        camPos.xyz,
        fragColor.xyz,
        fragMetallicRoughness.x, // metallic
        fragMetallicRoughness.y, // roughness
        lights[i].position.xyz,
        lights[i].color.xyz);
    }
    outColor=vec4(ReinhardNorm(lightVector),1.0);
    
    

}
