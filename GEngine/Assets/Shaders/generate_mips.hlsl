#include "Interop/GenerateMips.h"
#include "math.hlsli"

ConstantBuffer<GenerateMipsConstants> constantsCB : register(b0);
SamplerState texSampler : register(s0);

[shader("compute")]
[numthreads(8, 8, 1)]
void GenerateMipsCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    Texture2DArray<float4> inputTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2DArray<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint width, height, elements;
    outputTexture.GetDimensions(width, height, elements);

    float2 uv = GetCenterBiasedUV(dispatchThreadId.xy, uint2(width, height));
    outputTexture[dispatchThreadId] = inputTexture.SampleLevel(texSampler, float3(uv, dispatchThreadId.z), constantsCB.InputMip);
}
