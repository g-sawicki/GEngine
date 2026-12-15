#ifndef SHADER_INTEROP_FXAA_H
#define SHADER_INTEROP_FXAA_H

#include "Interop.h"

struct FxaaConstants {
    uint32_t InputIndex; // LDR color with luma in alpha
    uint32_t OutputIndex;
    float Subpix;           // Amount of sub-pixel aliasing removal (0 = off, 1 = softest)
    float EdgeThreshold;    // Minimum local contrast required to apply the algorithm
    float EdgeThresholdMin; // Trims the algorithm from processing darks
};

#endif // SHADER_INTEROP_FXAA_H
