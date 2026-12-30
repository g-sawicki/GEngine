#ifndef SHADER_MATERIAL_H
#define SHADER_MATERIAL_H

#include "Interop/Common.h"
#include "Interop/Material.h"
#include "brdf.hlsli"
#include "math.hlsli"
#include "root_signature.hlsli"

MaterialData LoadMaterialData(SceneInfo sceneInfo, uint materialIndex) {
    StructuredBuffer<MaterialData> materialDataSB = ResourceDescriptorHeap[sceneInfo.materialDataIndex];
    return materialDataSB[materialIndex];
}

// Discards the pixel if it fails the material's alpha test.
Surface SampleSurface(MaterialData materialData, float2 uv, float3 normal, float4 tangent) {
    Texture2D<float4> albedoTexture = ResourceDescriptorHeap[materialData.AlbedoIndex];
    Texture2D<float3> normalTexture = ResourceDescriptorHeap[materialData.NormalIndex];
    Texture2D<float3> roughnessMetallicTexture = ResourceDescriptorHeap[materialData.RoughnessMetallicIndex];

    const float4 albedo = albedoTexture.Sample(anisotropicWrapSampler, uv) * materialData.BaseColorFactor;
    if (albedo.a < materialData.AlphaCutoff)
        discard;
    const float3 normalTS = normalTexture.Sample(anisotropicWrapSampler, uv) * 2.0f - 1.0f;
    const float2 roughnessMetallic = roughnessMetallicTexture.Sample(anisotropicWrapSampler, uv).gb;

    Surface surface;
    surface.albedo = albedo.rgb;
    surface.alpha = albedo.a;
    surface.normal = TangentToWorldNormal(normalTS, normal, tangent);
    surface.roughness = roughnessMetallic.x * materialData.RoughnessFactor;
    surface.metallic = roughnessMetallic.y * materialData.MetallicFactor;
    return surface;
}

#endif // SHADER_MATERIAL_H
