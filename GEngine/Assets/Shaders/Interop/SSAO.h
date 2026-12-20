#ifndef SHADER_INTEROP_SSAO_H
#define SHADER_INTEROP_SSAO_H

#include "Interop.h"

INTEROP_CONSTANT uint32_t kMaxSamples = 16;
INTEROP_CONSTANT uint32_t kRandomVectorTextureSize = 4;

struct SSAOConstants {
    uint32_t NormalIndex;
    uint32_t DepthIndex;
    uint32_t RandomVectorIndex;
    uint32_t AmbientOcclusionIndex;
    float SampleRadius;
};

struct SampleData {
    float4 SampleOffsets[kMaxSamples];
};

#endif // SHADER_INTEROP_SSAO_H
