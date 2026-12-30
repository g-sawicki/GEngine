#include "Interop/IrradianceConvolution.h"
#include "cubemap.hlsli"
#include "math.hlsli"
#include "root_signature.hlsli"

ConstantBuffer<IrradianceConvolutionConstants> constantsCB : register(b0);

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void IrradianceConvolutionCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    TextureCube<float3> environmentTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2DArray<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint width, height, faceCount;
    outputTexture.GetDimensions(width, height, faceCount);

    const float2 uv = GetCenterBiasedUV(dispatchThreadId.xy, uint2(width, height));
    const float3 normal = CubeFaceDirection(dispatchThreadId.z, uv);
    const float3x3 TBN = BuildTBN(normal);

    const float sampleDelta = 0.025f;
    uint sampleCount = 0;
    float3 irradiance = float3(0.0f, 0.0f, 0.0f);
    [loop]
    for (float phi = 0.0f; phi < PI * 2.0f; phi += sampleDelta) {
        [loop]
        for (float theta = 0.0f; theta < PI * 0.5f; theta += sampleDelta) {
            const float3 tangentSample = float3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            const float3 sampleVec = mul(tangentSample, TBN);
            irradiance += environmentTexture.SampleLevel(linearClampSampler, sampleVec, 0.0f) * cos(theta) * sin(theta);
            ++sampleCount;
        }
    }
    irradiance = PI * irradiance * (1.0f / float(sampleCount));
    outputTexture[dispatchThreadId] = float4(irradiance, 1.0f);
}
