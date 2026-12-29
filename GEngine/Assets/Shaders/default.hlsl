#include "Interop/Common.h"
#include "Interop/ForwardLighting.h"
#include "Interop/Material.h"
#include "light.hlsli"

struct VSInput {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float2 uv : TEXCOORD;
};

struct PSInput {
    float4 position : SV_POSITION;
    float3 normal : TEXCOORD0;
    float3 tangent : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float3 worldPos : TEXCOORD3;
};

ConstantBuffer<ForwardLightingConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);
ConstantBuffer<CascadedShadowMapsData> csmDataCB : register(b2);
SamplerState texSampler : register(s0);
SamplerComparisonState shadowSampler : register(s1);
SamplerState linearClampSampler : register(s2);

[shader("vertex")]
PSInput VSMain(VSInput input, uint instanceId : SV_InstanceID) {
    StructuredBuffer<InstanceData> instanceDataSB = ResourceDescriptorHeap[sceneInfoCB.instanceDataIndex];
    const InstanceData instanceData = instanceDataSB[sceneInfoCB.instanceDataOffset + constantsCB.InstanceDataStart + instanceId];

    const float3 worldPos = mul(instanceData.world, float4(input.position, 1.0f));

    PSInput output;
    output.position = mul(float4(worldPos, 1.0f), sceneInfoCB.jitteredViewProjection);
    output.uv = input.uv;
    output.worldPos = worldPos;
    output.tangent = normalize(mul(instanceData.world, float4(input.tangent, 0.0f)));
    output.normal = normalize(mul(instanceData.normal, float4(input.normal, 0.0f)));
    return output;
}

[shader("pixel")]
float4 PSMain(PSInput input) : SV_TARGET {
    StructuredBuffer<MaterialData> materialDataSB = ResourceDescriptorHeap[sceneInfoCB.materialDataIndex];
    const MaterialData materialData = materialDataSB[constantsCB.MaterialIndex];

    Texture2D<float4> albedoTexture = ResourceDescriptorHeap[materialData.AlbedoIndex];
    Texture2D<float3> normalTexture = ResourceDescriptorHeap[materialData.NormalIndex];
    Texture2D<float3> roughnessMetallicTexture = ResourceDescriptorHeap[materialData.RoughnessMetallicIndex];
    Texture2DArray shadowTexture = ResourceDescriptorHeap[constantsCB.ShadowIndex];

    const float4 albedo = albedoTexture.Sample(texSampler, input.uv) * materialData.BaseColorFactor;
    if (albedo.a < materialData.AlphaCutoff)
        discard;
    const float3 normalTS = normalTexture.Sample(texSampler, input.uv) * 2.0f - 1.0f;
    float2 roughnessMetallic = roughnessMetallicTexture.Sample(texSampler, input.uv).gb;
    roughnessMetallic *= float2(materialData.RoughnessFactor, materialData.MetallicFactor);

    const float3 N = normalize(input.normal);
    const float3 T = normalize(input.tangent - dot(input.tangent, N) * N);
    const float3 B = cross(N, T);
    const float3x3 TBN = float3x3(T, B, N);

    const float3 normal = normalize(mul(normalTS, TBN));
    const float3 V = normalize(sceneInfoCB.cameraPosition - input.worldPos);

    Material material;
    material.albedo = albedo.rgb;
    material.roughness = roughnessMetallic.x;
    material.metallic = roughnessMetallic.y;

    float shadow = ComputeShadow(csmDataCB, shadowSampler, sceneInfoCB.cameraPosition, sceneInfoCB.cameraForward,
                                 input.worldPos, shadowTexture);

    float3 indirectLighting = CalculateIndirectLighting(sceneInfoCB, linearClampSampler, normal, V, material, 1.0f);

    float3 directLighting = CalculateDirectLighting(sceneInfoCB.lightIndex, sceneInfoCB.lightCount, input.worldPos, V, normal,
                                                    material, shadow);

    return float4(indirectLighting + directLighting, albedo.w);
}
