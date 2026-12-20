#include "PCH.hpp"

#include "DeviceDebug.hpp"

#include "Core/CommandLine.hpp"
#include "D3D12Common.hpp"

#include <string_view>

namespace GEngine {

using namespace Microsoft::WRL;

namespace {

struct Feature {
    bool DeviceDebugOptions::* Member;
    const wchar_t* Switch;
    std::string_view Label;
};

constexpr Feature FEATURES[]{
    {&DeviceDebugOptions::DebugLayer, L"--d3d-debug", "debug layer"},
    {&DeviceDebugOptions::GPUBasedValidation, L"--gpu-validation", "GPU-based validation"},
    {&DeviceDebugOptions::DRED, L"--dred", "DRED"},
};

void EnableDebugLayer(DeviceDebugOptions& options) {
    ComPtr<IDXGIDebug1> dxgiDebug;
    ComPtr<ID3D12Debug1> d3d12Debug;
    if (FAILED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug))) ||
        FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&d3d12Debug)))) {
        GE_CORE_WARN("D3D12 debug layer unavailable; install the Graphics Tools optional feature to use it");
        options.DebugLayer = false;
        options.GPUBasedValidation = false;
        return;
    }

    d3d12Debug->EnableDebugLayer();
    d3d12Debug->SetEnableGPUBasedValidation(options.GPUBasedValidation);
}

void EnableDRED(DeviceDebugOptions& options) {
    ComPtr<ID3D12DeviceRemovedExtendedDataSettings> settings;
    if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&settings)))) {
        GE_CORE_WARN("D3D12 DRED unavailable");
        options.DRED = false;
        return;
    }

    settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
    settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
}

} // namespace

void AppendDeviceDebugArguments(DeviceDebugOptions& options, std::vector<CommandLine::Argument>& args) {
    for (const Feature& feature : FEATURES)
        args.push_back({&(options.*feature.Member), feature.Switch});
}

DeviceDebugOptions EnableDeviceDebugFeatures(const DeviceDebugOptions& requested) {
    DeviceDebugOptions active{requested};
    if (active.GPUBasedValidation && !active.DebugLayer) {
        GE_CORE_INFO("Enabling the D3D12 debug layer, required by GPU-based validation");
        active.DebugLayer = true;
    }

    if (active.DebugLayer)
        EnableDebugLayer(active);
    if (active.DRED)
        EnableDRED(active);

    return active;
}

void ConfigureDeviceDebugMessages(ID3D12Device* device, const DeviceDebugOptions& active) {
    if (!active.DebugLayer)
        return;

    ComPtr<ID3D12InfoQueue> infoQueue;
    if (FAILED(device->QueryInterface(IID_PPV_ARGS(&infoQueue)))) {
        GE_CORE_WARN("D3D12 info queue unavailable; debug layer messages are not filtered");
        return;
    }

    const BOOL breakOnError{::IsDebuggerPresent()};
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, breakOnError);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, breakOnError);

    D3D12_MESSAGE_SEVERITY denySeverities[]{D3D12_MESSAGE_SEVERITY_INFO};
    D3D12_INFO_QUEUE_FILTER filter{};
    filter.DenyList.NumSeverities = static_cast<UINT>(std::size(denySeverities));
    filter.DenyList.pSeverityList = denySeverities;
    if (FAILED(infoQueue->PushStorageFilter(&filter)))
        GE_CORE_WARN("D3D12 info queue filter rejected; info messages are not filtered");
}

void ReportLiveObjects(const DeviceDebugOptions& active) {
    if (!active.DebugLayer)
        return;

    ComPtr<IDXGIDebug1> dxgiDebug;
    if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug)))) {
        dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL,
                                     DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
    }
}

std::string ToString(const DeviceDebugOptions& options) {
    std::string result;
    for (const Feature& feature : FEATURES) {
        if (!(options.*feature.Member))
            continue;
        if (!result.empty())
            result += ", ";
        result += feature.Label;
    }
    return result.empty() ? "none" : result;
}

} // namespace GEngine
