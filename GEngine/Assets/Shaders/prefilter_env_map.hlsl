#include "Interop/PrefilterEnvMap.h"
#include "math.hlsli"

ConstantBuffer<PrefilterEnvMapConstants> constantsCB : register(b0);
SamplerState texSampler : register(s0);

float RadicalInverse_VdC(uint bits) {
    bits = reversebits(bits);
    return float(bits) * 2.3283064365386963e-10f; // 1 / 2^32
}

float2 Hammersley(uint i, uint sampleCount) {
    return float2(float(i) / float(sampleCount), RadicalInverse_VdC(i));
}

float3 ImportanceSampleGGX(float2 Xi, float3 N, float roughness) {
    const float a = roughness * roughness;

    const float phi = 2.0f * PI * Xi.x;
    const float cosTheta = sqrt((1.0f - Xi.y) / (1.0f + (a * a - 1.0f) * Xi.y));
    const float sinTheta = sqrt(1.0f - cosTheta * cosTheta);
    const float3 H = float3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);

    const float3 up = abs(N.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
    const float3 tangent = normalize(cross(up, N));
    const float3 bitangent = cross(N, tangent);
    return normalize(tangent * H.x + bitangent * H.y + N * H.z);
}

float3 CubeFaceDirection(uint face, float2 uv) {
    const float u = uv.x * 2.0f - 1.0f;
    const float v = uv.y * 2.0f - 1.0f;

    float3 direction;
    switch (face) {
    case 0:  direction = float3(1.0f, -v, -u);  break; // +X
    case 1:  direction = float3(-1.0f, -v, u);  break; // -X
    case 2:  direction = float3(u, 1.0f, v);    break; // +Y
    case 3:  direction = float3(u, -1.0f, -v);  break; // -Y
    case 4:  direction = float3(u, -v, 1.0f);   break; // +Z
    default: direction = float3(-u, -v, -1.0f); break; // -Z
    }
    return normalize(direction);
}

static const uint kSampleCount = 1024;

[shader("compute")]
[numthreads(8, 8, 1)]
void PrefilterEnvMapCS(uint3 dispatchThreadId : SV_DispatchThreadID) {
    TextureCube<float3> inputTexture = ResourceDescriptorHeap[constantsCB.InputIndex];
    RWTexture2DArray<float4> outputTexture = ResourceDescriptorHeap[constantsCB.OutputIndex];

    uint width, height, faceCount;
    outputTexture.GetDimensions(width, height, faceCount);

    const float2 uv = GetCenterBiasedUV(dispatchThreadId.xy, uint2(width, height));
    const float3 N = CubeFaceDirection(dispatchThreadId.z, uv);

    float totalWeight = 0.0f;
    float3 prefilteredColor = 0.0f;
    for (uint i = 0; i < kSampleCount; ++i) {
        const float2 Xi = Hammersley(i, kSampleCount);
        const float3 H = ImportanceSampleGGX(Xi, N, constantsCB.Roughness);
        // View direction is unknown here, assume V = N
        const float3 L = reflect(-N, H);

        const float NdotL = saturate(dot(N, L));
        if (NdotL > 0.0f) {
            prefilteredColor += inputTexture.SampleLevel(texSampler, L, 0.0f) * NdotL;
            totalWeight += NdotL;
        }
    }

    outputTexture[dispatchThreadId] = float4(prefilteredColor / totalWeight, 1.0f);
}
