#ifndef SHADER_GBUFFER_H
#define SHADER_GBUFFER_H

float3 EncodeNormal(float3 normal) {
    return normal * 0.5f + 0.5f;
}

float3 DecodeNormal(float3 encodedNormal) {
    return normalize(encodedNormal * 2.0f - 1.0f);
}

#endif // SHADER_GBUFFER_H
