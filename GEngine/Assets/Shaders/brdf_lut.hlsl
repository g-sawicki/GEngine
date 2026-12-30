#include "Interop/BRDFLUT.h"
#include "brdf.hlsli"
#include "math.hlsli"
#include "root_signature.hlsli"

ConstantBuffer<BRDFLUTConstants> constantsCB : register(b0);

static const uint kSampleCount = 1024;

float2 IntegrateBRDF(float NdotV, float roughness) {
    const float3 N = float3(0.0f, 0.0f, 1.0f);
    const float3 V = float3(sqrt(1.0f - NdotV * NdotV), 0.0f, NdotV);
    const float k = kIndirect(roughness);

    float2 result = 0.0f;
    for (uint i = 0; i < kSampleCount; ++i) {
        const float2 Xi = Hammersley(i, kSampleCount);
        const float3 H = ImportanceSampleGGX(Xi, N, roughness);
        const float3 L = reflect(-V, H);

        const float NdotL = saturate(L.z);
        if (NdotL > 0.0f) {
            const float NdotH = saturate(H.z);
            const float VdotH = saturate(dot(V, H));

            const float weight = GeometrySmith(NdotV, NdotL, k) * VdotH / (NdotH * NdotV);
            const float Fc = pow(1.0f - VdotH, 5.0f);
            result += float2(1.0f - Fc, Fc) * weight;
        }
    }
    return result / float(kSampleCount);
}

[shader("compute")]
[RootSignature(ROOT_SIGNATURE)]
[numthreads(8, 8, 1)]
void BRDFLUTCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    RWTexture2D<float2> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint2 resolution;
    outputTexture.GetDimensions(resolution.x, resolution.y);

    const float2 uv = GetCenterBiasedUV(dispatchThreadId.xy, resolution);
    const float NdotV = uv.x;
    const float roughness = max(uv.y, kMinRoughness);
    outputTexture[dispatchThreadId.xy] = IntegrateBRDF(NdotV, roughness);
}
