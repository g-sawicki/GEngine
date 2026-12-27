#pragma once

#include "Core/Utility/Defines.hpp"

#include <vector>

namespace GEngine {

namespace CommandLine {
struct Argument;
}

struct DeviceDebugOptions {
    bool DebugLayer{IS_DEBUG_BUILD};
    bool GPUBasedValidation{};
    bool DRED{IS_DEBUG_BUILD};
};

void AppendDeviceDebugArguments(DeviceDebugOptions& options, std::vector<CommandLine::Argument>& args);

class DeviceDebug {
  public:
    explicit DeviceDebug(const DeviceDebugOptions& requested);
    ~DeviceDebug();

    GE_NO_COPY_NO_MOVE(DeviceDebug)

    [[nodiscard]] bool IsDebugLayerEnabled() const noexcept { return m_Options.DebugLayer; }

    void EnableBreakOnError(ID3D12Device* device) const;
    void LogMessages() const;

  private:
    DeviceDebugOptions m_Options;
    Microsoft::WRL::ComPtr<IDXGIInfoQueue> m_InfoQueue;
};

} // namespace GEngine
