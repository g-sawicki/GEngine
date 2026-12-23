#ifndef SHADER_INTEROP_BLUR_H
#define SHADER_INTEROP_BLUR_H

#include "Interop.h"

struct BlurConstants {
    uint32_t InputIndex;
    uint32_t OutputIndex;
    uint32_t Horizontal;
    uint32_t Radius;
};

#endif // SHADER_INTEROP_BLUR_H
