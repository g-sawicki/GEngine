#ifndef SHADER_BRDF_H
#define SHADER_BRDF_H

#include "math.hlsli"

static const float kMinRoughness = 0.045f;

struct Material {
    float3 albedo;
    float roughness;
    float metallic;
};

struct CookTorranceResult {
    float3 specular;
    float3 kD;
};

float3 ComputeF0(Material material) {
    return lerp(0.04f, material.albedo, material.metallic);
}

float3 ComputeDiffuseWeight(float3 F, float metallic) {
    return (1.0f - F) * (1.0f - metallic);
}

float DistributionTrowbridgeReitzGGX(float3 normal, float3 halfDir, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float NdotH = saturate(dot(normal, halfDir));
    float NdotH2 = NdotH * NdotH;
    float denominator = NdotH2 * (alpha2 - 1.0f) + 1.0f;
    denominator = PI * denominator * denominator;
    return alpha2 / denominator;
}

float kDirect(float roughness) {
    return (roughness + 1.0f) * (roughness + 1.0f) / 8.0f;
}

float GeometrySchlickGGX(float NdotV, float k) {
    return NdotV / (NdotV * (1.0f - k) + k);
}

float GeometrySmith(float3 normal, float3 viewDir, float3 lightDir, float k) {
    float NdotV = saturate(dot(normal, viewDir));
    float NdotL = saturate(dot(normal, lightDir));
    float ggx1 = GeometrySchlickGGX(NdotV, k);
    float ggx2 = GeometrySchlickGGX(NdotL, k);
    return ggx1 * ggx2;
}

float3 FresnelSchlick(float cosTheta, float3 F0, float3 F90) {
    return F0 + (F90 - F0) * pow(1.0f - cosTheta, 5.0f);
}

CookTorranceResult CookTorranceBRDF(float3 lightDir, float3 viewDir, float3 normal, Material material) {
    float3 L = -lightDir;
    float3 halfDir = normalize(viewDir + L);
    float roughness = max(material.roughness, kMinRoughness);
    float k = kDirect(roughness);
    float3 F0 = ComputeF0(material);

    float NdotL = saturate(dot(normal, L));
    float NdotV = saturate(dot(normal, viewDir));
    float cosTheta = saturate(dot(viewDir, halfDir));

    float D = DistributionTrowbridgeReitzGGX(normal, halfDir, roughness);
    float3 F = FresnelSchlick(cosTheta, F0, 1.0f);
    float G = GeometrySmith(normal, viewDir, L, k);
    float divisor = 4.0f * NdotL * NdotV + 0.0001f;

    CookTorranceResult result;
    result.specular = D * F * G / divisor;
    result.kD = ComputeDiffuseWeight(F, material.metallic);
    return result;
}

float3 IndirectDiffuse(float3 normal, float3 viewDir, Material material, float3 irradiance) {
    const float NdotV = saturate(dot(normal, viewDir));
    const float3 F0 = ComputeF0(material);
    const float3 F90 = max(1.0f - material.roughness, F0);
    const float3 F = FresnelSchlick(NdotV, F0, F90);
    const float3 kD = ComputeDiffuseWeight(F, material.metallic);
    return kD * material.albedo * irradiance;
}

#endif // SHADER_BRDF_H
