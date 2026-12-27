#include "PCH.hpp"

#include "DeviceDebug.hpp"

#include "Core/CommandLine.hpp"
#include "D3D12Common.hpp"

#include <string>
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

DeviceDebugOptions EnableFeatures(const DeviceDebugOptions& requested) {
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

ComPtr<IDXGIInfoQueue> CreateInfoQueue() {
    ComPtr<IDXGIInfoQueue> infoQueue;
    if (FAILED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&infoQueue)))) {
        GE_CORE_WARN("DXGI info queue unavailable; debug messages are not logged");
        return nullptr;
    }

    DXGI_INFO_QUEUE_MESSAGE_SEVERITY allowedSeverities[]{
        DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION,
        DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR,
        DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING,
    };
    DXGI_INFO_QUEUE_FILTER filter{};
    filter.AllowList.NumSeverities = static_cast<UINT>(std::size(allowedSeverities));
    filter.AllowList.pSeverityList = allowedSeverities;
    if (FAILED(infoQueue->PushStorageFilter(DXGI_DEBUG_ALL, &filter)))
        GE_CORE_WARN("DXGI info queue filter rejected; debug messages are not filtered");

    return infoQueue;
}

LogLevel ToLogLevel(DXGI_INFO_QUEUE_MESSAGE_SEVERITY severity) {
    switch (severity) {
    case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION:
        return LogLevel::Critical;
    case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR:
        return LogLevel::Error;
    case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING:
        return LogLevel::Warning;
    case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_INFO:
    case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_MESSAGE:
    default:
        return LogLevel::Info;
    }
}

} // namespace

void AppendDeviceDebugArguments(DeviceDebugOptions& options, std::vector<CommandLine::Argument>& args) {
    for (const Feature& feature : FEATURES)
        args.push_back({&(options.*feature.Member), feature.Switch});
}

DeviceDebug::DeviceDebug(const DeviceDebugOptions& requested) : m_Options(EnableFeatures(requested)) {
    if (m_Options.DebugLayer)
        m_InfoQueue = CreateInfoQueue();

    GE_CORE_INFO("D3D12 debug features: {}", ToString(m_Options));
}

DeviceDebug::~DeviceDebug() {
    if (!m_Options.DebugLayer)
        return;

    ComPtr<IDXGIDebug1> dxgiDebug;
    if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug)))) {
        dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL,
                                     DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
    }
    LogMessages();
}

void DeviceDebug::EnableBreakOnError(ID3D12Device* device) const {
    if (!m_Options.DebugLayer || !::IsDebuggerPresent())
        return;

    ComPtr<ID3D12InfoQueue> infoQueue;
    if (FAILED(device->QueryInterface(IID_PPV_ARGS(&infoQueue)))) {
        GE_CORE_WARN("D3D12 info queue unavailable; the debugger will not break on errors");
        return;
    }

    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
}

void DeviceDebug::LogMessages() const {
    if (!m_InfoQueue)
        return;

    const UINT64 messageCount{m_InfoQueue->GetNumStoredMessages(DXGI_DEBUG_ALL)};
    for (UINT64 i{}; i < messageCount; ++i) {
        SIZE_T size{};
        m_InfoQueue->GetMessage(DXGI_DEBUG_ALL, i, nullptr, &size);
        std::vector<std::byte> buffer(size);
        auto* const message = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(buffer.data());
        if (FAILED(m_InfoQueue->GetMessage(DXGI_DEBUG_ALL, i, message, &size)))
            continue;

        GE_CORE_LOG(ToLogLevel(message->Severity), "{} [#{}]", message->pDescription, message->ID);
    }
    m_InfoQueue->ClearStoredMessages(DXGI_DEBUG_ALL);
}

} // namespace GEngine
