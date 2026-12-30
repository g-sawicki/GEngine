#pragma once

#include "Interop/RootSignature.h"

#include <type_traits>

namespace GEngine {

void ThrowIfFailed(HRESULT hr, const std::source_location& loc = std::source_location::current());

void TransitionResource(ID3D12GraphicsCommandList* cmdList, ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                        D3D12_RESOURCE_STATES after);

constexpr uint32_t INVALID_BINDLESS_INDEX = 0xFFFFFFFF;
constexpr uint32_t kCubeFaceCount = 6;

template <typename T>
    requires(std::is_trivially_copyable_v<T> && sizeof(T) % sizeof(uint32_t) == 0 &&
             sizeof(T) <= MAX_ROOT_CONSTANTS * sizeof(uint32_t))
inline constexpr uint32_t RootConstantCount = sizeof(T) / sizeof(uint32_t);

} // namespace GEngine
