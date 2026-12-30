#pragma once

#include "Interop/Light.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace GEngine {

struct Frustum;
struct RenderInstance;

enum class CullFilter : uint8_t {
    All,
    ShadowCasters,
};

struct VisibleItems {
    std::vector<uint32_t> Indices;
};

struct CascadeVisibility {
    uint32_t Count{};
    std::array<VisibleItems, kMaxCascades> Cascades{};
};

void CullView(std::span<const RenderInstance> items, const Frustum& frustum, VisibleItems& visibleItems,
              CullFilter filter = CullFilter::All);

void CullShadowCascades(std::span<const RenderInstance> items, const CascadedShadowMapsData& cascades,
                        CascadeVisibility& cascadeVisibility);

} // namespace GEngine
