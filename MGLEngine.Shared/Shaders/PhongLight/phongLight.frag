#version 450
#extension GL_ARB_separate_shader_objects : enable
#extension GL_GOOGLE_include_directive : require

#include "../Shared/sceneLighting.glsl"

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec3 fragPos;
layout(location = 0) out vec4 outColor;


vec3 phongLight(vec3 posLight, vec3 ambientLight, vec3 colorLight, vec3 fragNormal,vec3 fragPos,vec3 camPos)
{

    vec3 lightDir = normalize(posLight.xyz-fragPos);
    vec3 viewDir  = normalize(camPos.xyz-fragPos);
    
    float diff = max(dot(fragNormal,lightDir),0.0); 

    vec3 reflection = (2*dot(lightDir,fragNormal))*fragNormal - lightDir;
    float ref = pow(max(dot(reflection,viewDir),0.0),128);

   //return (diff)*colorLight.rgb;

   return ambientLight*colorLight.rgb + (diff*diff + ref)*colorLight.rgb;
}

void main() {
    
    vec3 lightVector=vec3(0,0,0);
    for (uint i=0;i<lightCount; ++i)
    {
        lightVector+=phongLight(
        lights[i].position.xyz,
        ambientLight.xyz,
        lights[i].color.xyz,
        fragNormal,fragPos,camPos.xyz);
    }
    outColor =vec4(lightVector*fragColor.xyz,1.0);
    //outColor=vec4(camPos.xyz,1);
    

}

