#ifndef SHADER_BRDF_H
#define SHADER_BRDF_H

#include "math.hlsli"

static const float kMinRoughness = 0.045f;

struct Surface {
    float3 albedo;
    float alpha;
    float3 normal;
    float roughness;
    float metallic;
};

float3 ComputeF0(Surface surface) {
    return lerp(0.04f, surface.albedo, surface.metallic);
}

float3 ComputeDiffuseWeight(float3 F, float metallic) {
    return (1.0f - F) * (1.0f - metallic);
}

float DistributionTrowbridgeReitzGGX(float NdotH, float roughness) {
    const float alpha = roughness * roughness;
    const float alpha2 = alpha * alpha;
    const float NdotH2 = NdotH * NdotH;
    float denominator = NdotH2 * (alpha2 - 1.0f) + 1.0f;
    denominator = PI * denominator * denominator;
    return alpha2 / denominator;
}

float kDirect(float roughness) {
    return (roughness + 1.0f) * (roughness + 1.0f) / 8.0f;
}

float kIndirect(float roughness) {
    return roughness * roughness / 2.0f;
}

float GeometrySchlickGGX(float NdotV, float k) {
    return NdotV / (NdotV * (1.0f - k) + k);
}

float GeometrySmith(float NdotV, float NdotL, float k) {
    const float ggx1 = GeometrySchlickGGX(NdotV, k);
    const float ggx2 = GeometrySchlickGGX(NdotL, k);
    return ggx1 * ggx2;
}

float3 FresnelSchlick(float cosTheta, float3 F0, float3 F90) {
    return F0 + (F90 - F0) * pow(1.0f - cosTheta, 5.0f);
}

float3 EvaluateBRDF(float3 lightDir, float3 viewDir, Surface surface) {
    const float3 L = -lightDir;
    const float3 halfDir = normalize(viewDir + L);
    const float roughness = max(surface.roughness, kMinRoughness);
    const float k = kDirect(roughness);
    const float3 F0 = ComputeF0(surface);

    const float NdotL = saturate(dot(surface.normal, L));
    const float NdotV = saturate(dot(surface.normal, viewDir));
    const float NdotH = saturate(dot(surface.normal, halfDir));
    const float cosTheta = saturate(dot(viewDir, halfDir));

    const float D = DistributionTrowbridgeReitzGGX(NdotH, roughness);
    const float3 F = FresnelSchlick(cosTheta, F0, 1.0f);
    const float G = GeometrySmith(NdotV, NdotL, k);
    const float divisor = 4.0f * NdotL * NdotV + 0.0001f;

    const float3 kD = ComputeDiffuseWeight(F, surface.metallic);

    const float3 specular = D * F * G / divisor;
    const float3 diffuse = surface.albedo / PI * kD;
    return diffuse + specular;
}

float ComputeSpecularOcclusion(float NdotV, float ambientOcclusion, float roughness) {
    return saturate(pow(NdotV + ambientOcclusion, exp2(-16.0f * roughness - 1.0f)) - 1.0f + ambientOcclusion);
}

float3 IndirectLighting(Surface surface, float NdotV, float ambientOcclusion, float3 irradiance,
                        float3 prefilteredColor, float2 envBRDF) {
    const float3 specularReflectance = ComputeF0(surface) * envBRDF.x + envBRDF.y;
    const float3 kD = ComputeDiffuseWeight(specularReflectance, surface.metallic);

    const float specularOcclusion = ComputeSpecularOcclusion(NdotV, ambientOcclusion, surface.roughness);

    const float3 diffuse = kD * surface.albedo * irradiance;
    const float3 specular = specularReflectance * prefilteredColor;
    return diffuse * ambientOcclusion + specular * specularOcclusion;
}

float3 ImportanceSampleGGX(float2 Xi, float3 N, float roughness) {
    const float a = roughness * roughness;

    const float phi = 2.0f * PI * Xi.x;
    const float cosTheta = sqrt((1.0f - Xi.y) / (1.0f + (a * a - 1.0f) * Xi.y));
    const float sinTheta = sqrt(1.0f - cosTheta * cosTheta);
    const float3 H = float3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);

    const float3 up = abs(N.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
    const float3 tangent = normalize(cross(up, N));
    const float3 bitangent = cross(N, tangent);
    return normalize(tangent * H.x + bitangent * H.y + N * H.z);
}

#endif // SHADER_BRDF_H
