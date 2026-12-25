#ifndef MGL_TONE_MAPPING_GLSL
#define MGL_TONE_MAPPING_GLSL

// Apply to the accumulated linear lighting before sRGB attachment conversion.
vec3 ReinhardNorm(vec3 color)
{
    return color/(color+1.0);
}

#endif
