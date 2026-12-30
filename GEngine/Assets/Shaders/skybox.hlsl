#include "Interop/Common.h"
#include "Interop/Skybox.h"
#include "root_signature.hlsli"

struct PSInput {
    float4 position : SV_POSITION;
    float3 worldDir : TEXCOORD0;
};

ConstantBuffer<SkyboxConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

static const float2 kVertices[3] = {float2(-1.0f, -1.0f), float2(3.0f, -1.0f), float2(-1.0f, 3.0f)};

[shader("vertex")]
[RootSignature(ROOT_SIGNATURE)]
PSInput VSMain(uint vertexId : SV_VertexID) {
    const float4 position = float4(kVertices[vertexId], 1.0f, 1.0f);
    const float3 viewSpaceDir = mul(position, sceneInfoCB.inverseJitteredProjection).xyz;

    PSInput output;
    output.position = position;
    // Operands swapped to apply the inverse view rotation.
    output.worldDir = mul((float3x3)sceneInfoCB.view, viewSpaceDir);
    return output;
}

[shader("pixel")]
[RootSignature(ROOT_SIGNATURE)]
float4 PSMain(PSInput input) : SV_TARGET {
    TextureCube skyboxTexture = ResourceDescriptorHeap[constantsCB.SkyboxIndex];
    return skyboxTexture.Sample(linearWrapSampler, input.worldDir);
}
