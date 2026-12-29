#ifndef SHADER_LIGHT_H
#define SHADER_LIGHT_H

#include "Interop/Common.h"
#include "Interop/Light.h"
#include "Interop/PrefilterEnvMap.h"
#include "brdf.hlsli"

uint SelectCascade(CascadedShadowMapsData csmData, float viewDepth) {
    const uint3 exceeded = uint3(viewDepth > csmData.cascadeSplits.xyz);
    const uint cascade = exceeded.x + exceeded.y + exceeded.z;
    return min(cascade, max(csmData.cascadeCount, 1u) - 1);
}

float SampleCascadeShadow(CascadedShadowMapsData csmData, SamplerComparisonState shadowSampler, float3 worldPos,
                          Texture2DArray shadowMap, uint cascade) {
    float4 positionLightSpace = mul(float4(worldPos, 1.0f), csmData.lightViewProjection[cascade]);
    float3 ndc = positionLightSpace.xyz / positionLightSpace.w;
    float2 uv = float2(ndc.x * 0.5f + 0.5f, 1.0f - (ndc.y * 0.5f + 0.5f));

    float shadow = 0.0;
    [unroll]
    for (int x = -1; x <= 1; ++x) {
        [unroll]
        for (int y = -1; y <= 1; ++y) {
            float2 offset = float2(x, y) * csmData.shadowMapTexelSize;
            shadow +=
                shadowMap.SampleCmpLevelZero(shadowSampler, float3(uv + offset, cascade), ndc.z - csmData.shadowBias);
        }
    }

    return shadow / 9.0f;
}

float ComputeShadow(CascadedShadowMapsData csmData, SamplerComparisonState shadowSampler, float3 cameraPosition,
                    float3 cameraForward, float3 worldPos, Texture2DArray shadowMap) {
    if (!csmData.shadowEnabled || csmData.cascadeCount == 0)
        return 1.0f;

    float viewDepth = dot(worldPos - cameraPosition, cameraForward);
    uint cascade = SelectCascade(csmData, viewDepth);

    float shadow = SampleCascadeShadow(csmData, shadowSampler, worldPos, shadowMap, cascade);
    if (cascade < csmData.cascadeCount - 1) {
        const float split = csmData.cascadeSplits[cascade];
        const float blendStart = split * 0.8f;
        const float blend = saturate((viewDepth - blendStart) / max(split - blendStart, 1e-6f));
        shadow = lerp(shadow, SampleCascadeShadow(csmData, shadowSampler, worldPos, shadowMap, cascade + 1), blend);
    }

    return shadow;
}

float3 CalculateDirectionalLight(LightData lightData, float3 viewDir, float3 normal, Material material, float shadow) {
    float3 lightDir = normalize(lightData.direction);
    float NdotL = saturate(dot(normal, -lightDir));
    float3 radiance = lightData.color * lightData.intensity;
    float3 brdf = EvaluateBRDF(lightDir, viewDir, normal, material);
    return brdf * NdotL * radiance * shadow;
}

float3 CalculatePointLight(LightData lightData, float3 lightDir, float distanceSquared, float3 viewDir, float3 normal,
                           Material material) {
    const float attenuation = rcp(distanceSquared);
    float NdotL = saturate(dot(normal, -lightDir));
    float3 radiance = lightData.color * lightData.intensity * attenuation;
    float3 brdf = EvaluateBRDF(lightDir, viewDir, normal, material);
    return brdf * NdotL * radiance;
}

float3 CalculateLight(LightData lightData, float3 worldPos, float3 viewDir, float3 normal, Material material,
                      float shadow) {
    if (lightData.type == Directional)
        return CalculateDirectionalLight(lightData, viewDir, normal, material, shadow);

    float3 lightToWorldPos = worldPos - lightData.position;
    const float distanceSquared = max(dot(lightToWorldPos, lightToWorldPos), 1e-8f);
    float3 worldPosDir = lightToWorldPos * rsqrt(distanceSquared);
    float3 intensity = CalculatePointLight(lightData, worldPosDir, distanceSquared, viewDir, normal, material);

    if (lightData.type == Spot) {
        float3 lightDir = normalize(lightData.direction);
        float theta = dot(lightDir, worldPosDir);
        const float coneRange = max(lightData.cosInnerCone - lightData.cosOuterCone, 1e-6f);
        intensity *= saturate((theta - lightData.cosOuterCone) / coneRange);
    }

    return intensity;
}

float3 CalculateDirectLighting(uint32_t lightIndex, uint32_t lightCount, float3 worldPos, float3 viewDir, float3 normal,
                               Material material, float shadow) {
    StructuredBuffer<LightData> lightDataSB = ResourceDescriptorHeap[lightIndex];
    float3 result = 0.0f;
    for (uint32_t i = 0; i < lightCount; ++i) {
        LightData lightData = lightDataSB[i];
        result += CalculateLight(lightData, worldPos, viewDir, normal, material, shadow);
    }
    return result;
}

float3 CalculateIndirectLighting(SceneInfo sceneInfo, SamplerState iblSampler, float3 normal, float3 viewDir,
                                 Material material, float ambientOcclusion) {
    if (sceneInfo.irradianceIndex == kInvalidBindlessIndex)
        return 0.0f;

    TextureCube irradianceTexture = ResourceDescriptorHeap[sceneInfo.irradianceIndex];
    TextureCube prefilteredEnvMapTexture = ResourceDescriptorHeap[sceneInfo.prefilteredEnvMapIndex];
    Texture2D brdfLUTTexture = ResourceDescriptorHeap[sceneInfo.brdfLUTIndex];

    float NdotV = saturate(dot(normal, viewDir));
    float3 R = reflect(-viewDir, normal);

    const float3 irradiance = irradianceTexture.SampleLevel(iblSampler, normal, 0.0f).rgb;
    const float prefilteredMip = material.roughness * (kPrefilteredEnvMapMipCount - 1);
    const float3 prefilteredColor = prefilteredEnvMapTexture.SampleLevel(iblSampler, R, prefilteredMip).rgb;
    const float2 envBRDF = brdfLUTTexture.SampleLevel(iblSampler, float2(NdotV, material.roughness), 0.0f).rg;

    return IndirectLighting(material, NdotV, ambientOcclusion, irradiance, prefilteredColor, envBRDF);
}

#endif // SHADER_LIGHT_H
