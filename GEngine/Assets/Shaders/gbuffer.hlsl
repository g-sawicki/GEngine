#include "Interop/Common.h"
#include "Interop/GBuffer.h"
#include "gbuffer.hlsli"
#include "instance.hlsli"
#include "material.hlsli"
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
    const InstanceData instanceData = LoadInstanceData(sceneInfoCB, constantsCB.InstanceDataStart, instanceId);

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
    const MaterialData materialData = LoadMaterialData(sceneInfoCB, constantsCB.MaterialIndex);
    const Surface surface = SampleSurface(materialData, input.uv, input.normal, input.tangent);

    GBufferRenderTargets output;
    output.Albedo = float4(surface.albedo, surface.alpha);
    output.Normal = float4(EncodeNormal(surface.normal), 0.0f);
    output.RoughnessMetallic = float2(surface.roughness, surface.metallic);
    const float2 pixelUV = input.position.xy / float2(sceneInfoCB.screenResolution);
    output.MotionVectors = ComputeMotionVector(pixelUV, sceneInfoCB.jitterNDC, input.previousClip);
    return output;
}
