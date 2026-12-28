#ifndef SHADER_INTEROP_GBUFFER_H
#define SHADER_INTEROP_GBUFFER_H

#include "Interop.h"

INTEROP_CONSTANT float kUnwrittenMotionVector = kHalfMax;

struct GBufferConstants {
    uint32_t MaterialIndex;
    uint32_t InstanceDataStart;
};

#endif // SHADER_INTEROP_GBUFFER_H
