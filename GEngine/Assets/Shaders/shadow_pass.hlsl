#include "Interop/Common.h"
#include "Interop/Light.h"
#include "Interop/ShadowPass.h"

struct VSInput {
    float3 position : POSITION;
};

struct PSInput {
    float4 position : SV_POSITION;
};

ConstantBuffer<ShadowPassConstants> constantsCB : register(b0);
ConstantBuffer<CascadedShadowMapsData> cascadedShadowMapsDataCB : register(b1);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b2);

[shader("vertex")]
PSInput VSMain(VSInput input, uint instanceId : SV_InstanceID) {
    StructuredBuffer<InstanceData> instanceDataSB = ResourceDescriptorHeap[sceneInfoCB.instanceDataIndex];
    const InstanceData instanceData = instanceDataSB[sceneInfoCB.instanceDataOffset + constantsCB.InstanceDataStart + instanceId];

    PSInput output;
    const float3 worldPos = mul(instanceData.world, float4(input.position, 1.0f));
    const row_major float4x4 lightViewProjection = cascadedShadowMapsDataCB.lightViewProjection[constantsCB.CascadeIndex];
    output.position = mul(float4(worldPos, 1.0f), lightViewProjection);
    return output;
}

[shader("pixel")]
void PSMain(PSInput input) {}
