#ifndef SHADER_INTEROP_MATERIAL_H
#define SHADER_INTEROP_MATERIAL_H

#include "Interop.h"

INTEROP_CONSTANT uint32_t kMaxMaterials = 65536;

struct MaterialData {
    float4 BaseColorFactor;
    uint32_t AlbedoIndex;
    uint32_t NormalIndex;
    uint32_t RoughnessMetallicIndex;
    float MetallicFactor;
    float RoughnessFactor;
    float AlphaCutoff;
};

#endif // SHADER_INTEROP_MATERIAL_H
