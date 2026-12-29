#ifndef SHADER_INTEROP_PREFILTER_ENV_MAP_H
#define SHADER_INTEROP_PREFILTER_ENV_MAP_H

#include "Interop.h"

INTEROP_CONSTANT uint32_t kPrefilteredEnvMapMipCount = 5;

struct PrefilterEnvMapConstants {
    uint32_t InputIndex;
    uint32_t OutputIndex;
    float Roughness;
};

#endif // SHADER_INTEROP_PREFILTER_ENV_MAP_H
