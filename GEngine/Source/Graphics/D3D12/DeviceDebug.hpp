#pragma once

#include "Core/Utility/Defines.hpp"

#include <string>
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
[[nodiscard]] DeviceDebugOptions EnableDeviceDebugFeatures(const DeviceDebugOptions& requested);
void ConfigureDeviceDebugMessages(ID3D12Device* device, const DeviceDebugOptions& active);
void ReportLiveObjects(const DeviceDebugOptions& active);
[[nodiscard]] std::string ToString(const DeviceDebugOptions& options);

} // namespace GEngine
