#include "Interop/Common.h"
#include "Interop/GBuffer.h"
#include "Interop/Material.h"
#include "math.hlsli"
#include "root_signature.hlsli"

struct VSInput {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 uv : TEXCOORD;
};

struct PSInput {
    float4 position : SV_POSITION;
    float3 normal : TEXCOORD0;
    float4 tangent : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 previousClip : TEXCOORD3;
};

struct GBufferRenderTargets {
    float4 Albedo : SV_TARGET0;
    float4 Normal : SV_TARGET1;
    float2 RoughnessMetallic : SV_TARGET2;
    float2 MotionVectors : SV_TARGET3;
};

ConstantBuffer<GBufferConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

[shader("vertex")]
[RootSignature(ROOT_SIGNATURE)]
PSInput VSMain(VSInput input, uint instanceId : SV_InstanceID) {
    StructuredBuffer<InstanceData> instanceDataSB = ResourceDescriptorHeap[sceneInfoCB.instanceDataIndex];
    const InstanceData instanceData = instanceDataSB[sceneInfoCB.instanceDataOffset + constantsCB.InstanceDataStart + instanceId];

    PSInput output;
    const float3 worldPos = mul(instanceData.world, float4(input.position, 1.0f));
    output.position = mul(float4(worldPos, 1.0f), sceneInfoCB.jitteredViewProjection);
    output.normal = normalize(mul(instanceData.normal, float4(input.normal, 0.0f)));
    output.tangent = float4(normalize(mul(instanceData.world, float4(input.tangent.xyz, 0.0f))), input.tangent.w);
    output.uv = input.uv;
    const float3 previousWorldPos = mul(instanceData.previousWorld, float4(input.position, 1.0f));
    output.previousClip = mul(float4(previousWorldPos, 1.0f), sceneInfoCB.previousViewProjection);
    return output;
}

[shader("pixel")]
[RootSignature(ROOT_SIGNATURE)]
GBufferRenderTargets PSMain(PSInput input) {
    StructuredBuffer<MaterialData> materialDataSB = ResourceDescriptorHeap[sceneInfoCB.materialDataIndex];
    const MaterialData materialData = materialDataSB[constantsCB.MaterialIndex];

    Texture2D<float4> albedoTexture = ResourceDescriptorHeap[materialData.AlbedoIndex];
    Texture2D<float3> normalTexture = ResourceDescriptorHeap[materialData.NormalIndex];
    Texture2D<float3> roughnessMetallicTexture = ResourceDescriptorHeap[materialData.RoughnessMetallicIndex];

    const float4 albedo = albedoTexture.Sample(anisotropicWrapSampler, input.uv) * materialData.BaseColorFactor;
    if (albedo.a < materialData.AlphaCutoff)
        discard;
    const float3 normalTS = normalTexture.Sample(anisotropicWrapSampler, input.uv) * 2.0f - 1.0f;
    float2 roughnessMetallic = roughnessMetallicTexture.Sample(anisotropicWrapSampler, input.uv).gb;
    roughnessMetallic *= float2(materialData.RoughnessFactor, materialData.MetallicFactor);

    const float3 normal = TangentToWorldNormal(normalTS, input.normal, input.tangent);

    GBufferRenderTargets output;
    output.Albedo = albedo;
    output.Normal = float4(normal * 0.5f + 0.5f, 0.0f);
    output.RoughnessMetallic = roughnessMetallic;
    const float2 pixelUV = input.position.xy / float2(sceneInfoCB.screenResolution);
    output.MotionVectors = ComputeMotionVector(pixelUV, sceneInfoCB.jitterNDC, input.previousClip);
    return output;
}
