#ifndef SHADER_INTEROP_SHADOW_PASS_H
#define SHADER_INTEROP_SHADOW_PASS_H

#include "Interop.h"

struct ShadowPassConstants {
    uint32_t MaterialIndex;
    uint32_t InstanceDataStart;
    uint32_t CascadeIndex;
};

#endif // SHADER_INTEROP_SHADOW_PASS_H
