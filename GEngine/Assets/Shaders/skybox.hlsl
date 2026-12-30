#include "Interop/Common.h"
#include "Interop/Skybox.h"
#include "root_signature.hlsli"

struct VSInput {
    float3 position : POSITION;
};

struct PSInput {
    float4 position : SV_POSITION;
    float3 worldDir : TEXCOORD0;
};

ConstantBuffer<SkyboxConstants> constantsCB : register(b0);
ConstantBuffer<SceneInfo> sceneInfoCB : register(b1);

[shader("vertex")]
[RootSignature(ROOT_SIGNATURE)]
PSInput VSMain(VSInput input) {
    float3 worldDir = input.position;

    PSInput output;
    output.worldDir = worldDir;
    output.position = mul(float4(mul(worldDir, (float3x3)sceneInfoCB.view), 1.0f), sceneInfoCB.jitteredProjection);
    output.position.z = output.position.w; // lock the skybox to the far plane
    return output;
}

[shader("pixel")]
[RootSignature(ROOT_SIGNATURE)]
float4 PSMain(PSInput input) : SV_TARGET {
    TextureCube skyboxTexture = ResourceDescriptorHeap[constantsCB.SkyboxIndex];
    return skyboxTexture.Sample(linearWrapSampler, input.worldDir);
}
