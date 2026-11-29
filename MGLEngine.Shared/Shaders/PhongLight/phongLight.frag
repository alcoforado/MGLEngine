#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec3 fragPos;
layout(location = 0) out vec4 outColor;


// 2. Storage Buffer (SSBO) - Variable-length array
struct Light {
    vec4 position;
    vec4 color;
    float ambientLight;
    float reserved1;
    float reserved3;
    float reserved4;
};

layout(set = 0, binding = 8, std140) uniform CamLight {
     vec4 pos;
     vec4 lcolor;
     vec4 parameters;
} camLight;


layout(std430, set = 0, binding = 9) readonly buffer LightSSBO {
     uint lightCount;
     Light lights[];
};


vec3 phongLight(vec3 posLight, float ambientLight, vec3 colorLight, vec3 fragNormal,vec3 fragPos)
{
    vec3 ambient = ambientLight*colorLight.rgb;
    vec3 lightDir = normalize(posLight.xyz-fragPos);
    float diff = max(dot(fragNormal,lightDir),0.0); 
    vec3 diffuse=diff*colorLight.rgb;
    return diffuse+ambient;
}

void main() {
    
    vec3 lightVector=vec3(0,0,0);
    for (uint i=0;i<lightCount; ++i)
    {
        lightVector+=phongLight(
        lights[i].position.xyz,
        lights[i].ambientLight,
        lights[i].color.xyz,
        fragNormal,fragPos);
    }
    lightVector+=phongLight(
    camLight.pos.xyz,
    camLight.parameters[0], //ambient light
    camLight.lcolor.rgb,
    fragNormal,
    fragPos);


    outColor =vec4(lightVector*fragColor.rgb,1.0);
}