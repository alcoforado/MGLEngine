#ifndef MGL_PBR_LIGHTING_GLSL
#define MGL_PBR_LIGHTING_GLSL

const float PI = 3.14159265359;

float distributionGGX(float cos_N_H, float roughness) {
    float r2  = roughness * roughness;
    float r4 = r2*r2;
    float denom = cos_N_H*cos_N_H * (r4 - 1.0) + 1.0;
    // Prevent 0/0 at the GGX peak when roughness is zero.
    return r4 / max(PI * denom * denom, 1e-12);
}

float geometrySchlickGGX(float NdotV, float k) {
    return NdotV / (NdotV * (1.0 - k) + k);
}

float geometrySmith(float cos_N_V, float cos_N_L, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0; // direct lighting remap
    return geometrySchlickGGX(cos_N_V,k)*geometrySchlickGGX(cos_N_L,k);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// Inputs and the returned lighting contribution are in linear space.
vec3 pbrLight(
    vec3 pos, vec3 posNormal, vec3 camPos,
    vec3 albedo, float metallic, float roughness,
    vec3 lightPos, vec3 lightColor
) {
    vec3 toLight = lightPos - pos;
    float dist2 = max(dot(toLight, toLight), 1e-4);
    vec3 V = normalize(camPos-pos);//view vector
    vec3 L = normalize(toLight); //light vector
    vec3 H = normalize(V + L); //midway vector
    float cos_N_V = max(dot(posNormal,V),0.0);
    float cos_N_L = max(dot(posNormal,L),0.0);
    float cos_N_H = max(dot(posNormal,H), 0.0);
    float cos_H_V = max(dot(H,V),0.0);
    vec3 radiance = lightColor / dist2; // inverse-square falloff

    float D = distributionGGX(cos_N_H, roughness);
    float G = geometrySmith(cos_N_V, cos_N_L, roughness);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3  F = fresnelSchlick(cos_H_V, F0);

    //Cook-Torrance specular BRDF term
    vec3 spec = (D * G * F) / max(4.0 * cos_N_V * cos_N_L,  1e-4);

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);

    return (kD * albedo / PI + spec) * radiance * cos_N_L;
}

#endif
