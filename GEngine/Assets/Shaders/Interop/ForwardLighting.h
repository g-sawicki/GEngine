#ifndef SHADER_INTEROP_FORWARD_LIGHTING_H
#define SHADER_INTEROP_FORWARD_LIGHTING_H

#include "Interop.h"

struct ForwardLightingConstants {
    uint32_t MaterialIndex;
    uint32_t InstanceDataStart;
    uint32_t ShadowIndex;
};

#endif // SHADER_INTEROP_FORWARD_LIGHTING_H
