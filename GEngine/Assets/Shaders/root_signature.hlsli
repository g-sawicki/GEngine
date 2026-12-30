#ifndef SHADER_ROOT_SIGNATURE_H
#define SHADER_ROOT_SIGNATURE_H

#include "Interop/RootSignature.h"

#define STRINGIFY_EXPANDED(x) #x
#define STRINGIFY(x) STRINGIFY_EXPANDED(x)

// Registers in space1 must match the shared samplers below.
#define SHARED_STATIC_SAMPLERS \
    "StaticSampler(s0, space = 1, filter = FILTER_MIN_MAG_MIP_LINEAR, " \
        "addressU = TEXTURE_ADDRESS_CLAMP, addressV = TEXTURE_ADDRESS_CLAMP, addressW = TEXTURE_ADDRESS_CLAMP), " \
    "StaticSampler(s1, space = 1, filter = FILTER_MIN_MAG_MIP_LINEAR, " \
        "addressU = TEXTURE_ADDRESS_WRAP, addressV = TEXTURE_ADDRESS_WRAP, addressW = TEXTURE_ADDRESS_WRAP), " \
    "StaticSampler(s2, space = 1, filter = FILTER_MIN_MAG_MIP_POINT, " \
        "addressU = TEXTURE_ADDRESS_WRAP, addressV = TEXTURE_ADDRESS_WRAP, addressW = TEXTURE_ADDRESS_WRAP), " \
    "StaticSampler(s3, space = 1, filter = FILTER_ANISOTROPIC, maxAnisotropy = 16, " \
        "addressU = TEXTURE_ADDRESS_WRAP, addressV = TEXTURE_ADDRESS_WRAP, addressW = TEXTURE_ADDRESS_WRAP), " \
    "StaticSampler(s4, space = 1, filter = FILTER_COMPARISON_MIN_MAG_MIP_LINEAR, " \
        "comparisonFunc = COMPARISON_LESS_EQUAL, borderColor = STATIC_BORDER_COLOR_OPAQUE_WHITE, " \
        "addressU = TEXTURE_ADDRESS_BORDER, addressV = TEXTURE_ADDRESS_BORDER, addressW = TEXTURE_ADDRESS_BORDER)"

#define EQUIRECT_STATIC_SAMPLER \
    "StaticSampler(s0, filter = FILTER_MIN_MAG_MIP_LINEAR, " \
        "addressU = TEXTURE_ADDRESS_WRAP, addressV = TEXTURE_ADDRESS_CLAMP, addressW = TEXTURE_ADDRESS_CLAMP)"

#define ROOT_SIGNATURE \
    "RootFlags(ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED), " \
    "RootConstants(num32BitConstants = " STRINGIFY(MAX_ROOT_CONSTANTS) ", b0), " \
    "CBV(b1), " \
    "CBV(b2), " \
    SHARED_STATIC_SAMPLERS ", " \
    EQUIRECT_STATIC_SAMPLER

SamplerState linearClampSampler : register(s0, space1);
SamplerState linearWrapSampler : register(s1, space1);
SamplerState pointWrapSampler : register(s2, space1);
SamplerState anisotropicWrapSampler : register(s3, space1);
SamplerComparisonState shadowSampler : register(s4, space1);

#endif // SHADER_ROOT_SIGNATURE_H
