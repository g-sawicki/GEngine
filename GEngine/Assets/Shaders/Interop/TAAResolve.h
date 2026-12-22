#ifndef SHADER_INTEROP_TAA_RESOLVE_H
#define SHADER_INTEROP_TAA_RESOLVE_H

#include "Interop.h"

struct TAAResolveConstants {
    uint32_t InputIndex;
    uint32_t HistoryIndex;
    uint32_t MotionVectorsIndex;
    uint32_t OutputIndex;
    float BlendFactor;
    uint32_t HistoryValid;
};

#endif // SHADER_INTEROP_TAA_RESOLVE_H
