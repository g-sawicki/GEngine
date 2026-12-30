#ifndef SHADER_MATH_H
#define SHADER_MATH_H

static const float PI = 3.14159265358979323846264f;

float Luminance(float3 color) {
    return dot(color, float3(0.2126f, 0.7152f, 0.0722f));
}

float3 DepthReprojection(float depth, float2 uv, row_major float4x4 inverseMatrix) {
    float3 ndc = float3(uv * 2.0f - 1.0f, depth);
    ndc.y = -ndc.y;
    float4 homogeneous = mul(float4(ndc, 1.0f), inverseMatrix);
    float3 position = homogeneous.xyz / homogeneous.w;
    return position;
}

float2 GetCenterBiasedUV(uint2 pixelCoord, uint2 resolution) {
    return (float2(pixelCoord) + 0.5f) / float2(resolution);
}

float2 UVToNDC(float2 uv) {
    return float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f);
}

float2 NDCToUV(float2 ndc) {
    return float2(ndc.x * 0.5f + 0.5f, 0.5f - ndc.y * 0.5f);
}

float2 ComputeMotionVector(float2 pixelUV, float2 jitterNDC, float4 previousClip) {
    const float2 currentNDC = UVToNDC(pixelUV) - jitterNDC;
    const float2 previousNDC = previousClip.xy / previousClip.w;
    return NDCToUV(currentNDC) - NDCToUV(previousNDC);
}

float3 TangentToWorldNormal(float3 normalTS, float3 normal, float4 tangent) {
    const float3 N = normalize(normal);
    const float3 T = normalize(tangent.xyz - dot(tangent.xyz, N) * N);
    const float3 B = cross(N, T) * tangent.w;
    return normalize(mul(normalTS, float3x3(T, B, N)));
}

float3x3 BuildTBN(float3 normal) {
    const float3 up = abs(normal.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
    const float3 tangent = normalize(cross(up, normal));
    const float3 bitangent = cross(normal, tangent);
    return float3x3(tangent, bitangent, normal);
}

float RadicalInverse_VdC(uint bits) {
    bits = reversebits(bits);
    return float(bits) * 2.3283064365386963e-10f; // 1 / 2^32
}

float2 Hammersley(uint i, uint sampleCount) {
    return float2(float(i) / float(sampleCount), RadicalInverse_VdC(i));
}

#endif // SHADER_MATH_H
