#ifndef SHADER_INTEROP_SHADOW_PASS_H
#define SHADER_INTEROP_SHADOW_PASS_H

#include "Interop.h"

struct ShadowPassConstants {
    uint32_t CascadeIndex;
    uint32_t InstanceDataStart;
    uint32_t AlbedoIndex;
    float AlphaCutoff;
};

#endif // SHADER_INTEROP_SHADOW_PASS_H
