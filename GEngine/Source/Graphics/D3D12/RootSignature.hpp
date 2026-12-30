#pragma once

#include "Core/Utility/Defines.hpp"
#include "Device.hpp"

#include <filesystem>

namespace GEngine {

class RootSignature {
  public:
    RootSignature(Device& device, const std::filesystem::path& path);

    GE_NO_COPY_DEFAULT_MOVE(RootSignature)

    [[nodiscard]] ID3D12RootSignature* Get() const noexcept { return m_RootSignature.Get(); }

  private:
    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_RootSignature;
};

} // namespace GEngine
