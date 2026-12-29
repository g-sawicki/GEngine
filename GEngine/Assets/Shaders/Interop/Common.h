#ifndef SHADER_INTEROP_COMMON_H
#define SHADER_INTEROP_COMMON_H

#include "Interop.h"

INTEROP_CONSTANT uint32_t kInvalidBindlessIndex = 0xFFFFFFFF;

struct SceneInfo {
    row_major float4x4 view;
    row_major float4x4 viewProjection;
    row_major float4x4 previousViewProjection;
    row_major float4x4 jitteredProjection;
    row_major float4x4 jitteredViewProjection;
    row_major float4x4 inverseJitteredProjection;
    row_major float4x4 inverseJitteredViewProjection;
    float3 cameraPosition;
    float pad0;
    float3 previousCameraPosition;
    float pad1;
    float3 cameraForward;
    float pad2;
    uint2 screenResolution;
    uint32_t lightCount;
    uint32_t lightIndex;
    uint32_t irradianceIndex;
    uint32_t prefilteredEnvMapIndex;
    uint32_t brdfLUTIndex;
    uint32_t instanceDataIndex;
    uint32_t instanceDataOffset;
    uint32_t materialDataIndex;
    float2 jitterNDC;
};

struct InstanceData {
    row_major float3x4 world;
    row_major float3x4 normal;
    row_major float3x4 previousWorld;
};

#endif // SHADER_INTEROP_COMMON_H
