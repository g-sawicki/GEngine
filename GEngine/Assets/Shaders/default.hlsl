#include "Interop/Common.h"
#include "Interop/ForwardLighting.h"
#include "instance.hlsli"
#include "light.hlsli"
#include "material.hlsli"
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
    float3 worldPos : TEXCOORD3;
};

ConstantBuffer<ForwardLightingConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);
ConstantBuffer<CascadedShadowMapsData> csmDataCB : register(b2);

[shader("vertex")]
[RootSignature(ROOT_SIGNATURE)]
PSInput VSMain(VSInput input, uint instanceId : SV_InstanceID) {
    const InstanceData instanceData = LoadInstanceData(sceneInfoCB, constantsCB.InstanceDataStart, instanceId);

    const float3 worldPos = mul(instanceData.world, float4(input.position, 1.0f));

    PSInput output;
    output.position = mul(float4(worldPos, 1.0f), sceneInfoCB.jitteredViewProjection);
    output.uv = input.uv;
    output.worldPos = worldPos;
    output.tangent = float4(normalize(mul(instanceData.world, float4(input.tangent.xyz, 0.0f))), input.tangent.w);
    output.normal = normalize(mul(instanceData.normal, float4(input.normal, 0.0f)));
    return output;
}

[shader("pixel")]
[RootSignature(ROOT_SIGNATURE)]
float4 PSMain(PSInput input) : SV_TARGET {
    const MaterialData materialData = LoadMaterialData(sceneInfoCB, constantsCB.MaterialIndex);
    const Surface surface = SampleSurface(materialData, input.uv, input.normal, input.tangent);

    const float3 V = normalize(sceneInfoCB.cameraPosition - input.worldPos);

    Texture2DArray shadowTexture = ResourceDescriptorHeap[constantsCB.ShadowIndex];
    float shadow = ComputeShadow(csmDataCB, sceneInfoCB.cameraPosition, sceneInfoCB.cameraForward, input.worldPos,
                                 shadowTexture);

    float3 indirectLighting = CalculateIndirectLighting(sceneInfoCB, surface, V, 1.0f);

    float3 directLighting = CalculateDirectLighting(sceneInfoCB.lightIndex, sceneInfoCB.lightCount, input.worldPos, V,
                                                    surface, shadow);

    return float4(indirectLighting + directLighting, surface.alpha);
}
