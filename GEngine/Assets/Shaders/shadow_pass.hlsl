#include "Interop/Common.h"
#include "Interop/Light.h"
#include "Interop/Material.h"
#include "Interop/ShadowPass.h"
#include "root_signature.hlsli"

struct VSInput {
    float3 position : POSITION;
    float2 uv : TEXCOORD;
};

struct PSInput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

ConstantBuffer<ShadowPassConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);
ConstantBuffer<CascadedShadowMapsData> cascadedShadowMapsDataCB : register(b2);

[shader("vertex")]
[RootSignature(ROOT_SIGNATURE)]
PSInput VSMain(VSInput input, uint instanceId : SV_InstanceID) {
    StructuredBuffer<InstanceData> instanceDataSB = ResourceDescriptorHeap[sceneInfoCB.instanceDataIndex];
    const InstanceData instanceData = instanceDataSB[sceneInfoCB.instanceDataOffset + constantsCB.InstanceDataStart + instanceId];

    PSInput output;
    const float3 worldPos = mul(instanceData.world, float4(input.position, 1.0f));
    const row_major float4x4 lightViewProjection = cascadedShadowMapsDataCB.lightViewProjection[constantsCB.CascadeIndex];
    output.position = mul(float4(worldPos, 1.0f), lightViewProjection);
    output.uv = input.uv;
    return output;
}

[shader("pixel")]
[RootSignature(ROOT_SIGNATURE)]
void PSMain(PSInput input) {
    StructuredBuffer<MaterialData> materialDataSB = ResourceDescriptorHeap[sceneInfoCB.materialDataIndex];
    const MaterialData materialData = materialDataSB[constantsCB.MaterialIndex];

    Texture2D<float4> albedoTexture = ResourceDescriptorHeap[materialData.AlbedoIndex];
    const float alpha = albedoTexture.Sample(linearWrapSampler, input.uv).a * materialData.BaseColorFactor.a;
    if (alpha < materialData.AlphaCutoff)
        discard;
}
