#include "Interop/EquirectangularToCubeMap.h"
#include "cubemap.hlsli"
#include "math.hlsli"
#include "root_signature.hlsli"

ConstantBuffer<EquirectangularToCubeMapConstants> constantsCB : register(b0);

SamplerState equirectSampler : register(s0);

float2 DirectionToEquirectUV(float3 direction) {
    // horizontal angle in [-pi, pi]
    const float theta = atan2(direction.z, direction.x);
    // vertical angle in [-pi/2, pi/2]
    const float phi = asin(clamp(direction.y, -1.0f, 1.0f));
    return float2(0.5f + theta / (2.0f * PI), 0.5f - phi / PI);
}

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void EquirectangularToCubeMapCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    Texture2D<float3> inputTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2DArray<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint width, height, faceCount;
    outputTexture.GetDimensions(width, height, faceCount);

    const float2 outputUV = GetCenterBiasedUV(dispatchThreadId.xy, uint2(width, height));
    const float3 direction = CubeFaceDirection(dispatchThreadId.z, outputUV);

    const float2 inputUV = DirectionToEquirectUV(direction);
    const float3 color = min(inputTexture.SampleLevel(equirectSampler, inputUV, 0.0f), kHalfMax);
    outputTexture[dispatchThreadId] = float4(color, 1.0f);
}
