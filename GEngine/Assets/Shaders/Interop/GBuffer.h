#ifndef SHADER_INTEROP_GBUFFER_H
#define SHADER_INTEROP_GBUFFER_H

#include "Interop.h"

INTEROP_CONSTANT float kUnwrittenMotionVector = kHalfMax;

struct GBufferConstants {
    uint32_t AlbedoIndex;
    uint32_t NormalIndex;
    uint32_t RoughnessMetallicIndex;
    uint32_t InstanceDataStart;
    float AlphaCutoff;
};

#endif // SHADER_INTEROP_GBUFFER_H
