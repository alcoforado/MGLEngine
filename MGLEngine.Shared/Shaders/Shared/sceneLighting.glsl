//? #version 450
#ifndef MGL_SCENE_LIGHTING_GLSL
#define MGL_SCENE_LIGHTING_GLSL

struct Light {
    vec4 position;
    vec4 color;
    float reserved;
    float reserved1;
    float reserved2;
    float reserved3;
};

layout(std430, set = 0, binding = 9) readonly buffer LightSSBO {
     uint lightCount;
     uint pad_0;
     uint pad_1;
     uint pad_2;
     Light lights[];
};

layout(set=0,binding=8) uniform SceneInfo {
    vec4 camPos;
    vec4 ambientLight;
};




#endif
