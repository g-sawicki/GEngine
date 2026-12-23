#ifndef SHADER_INTEROP_BLUR_KERNEL_H
#define SHADER_INTEROP_BLUR_KERNEL_H

#include "Interop.h"

INTEROP_CONSTANT uint32_t kMaxBlurWeights = 64;

struct BlurWeights {
    float4 Weights[kMaxBlurWeights / 4];
};

#endif // SHADER_INTEROP_BLUR_KERNEL_H
