#include "PCH.hpp"

#include "CommandList.hpp"
#include "Device.hpp"

#include "D3D12Common.hpp"

namespace GEngine {

using namespace Microsoft::WRL;

ComPtr<IDXGIFactory6> Device::CreateDXGIFactory(const bool debug) {
    ComPtr<IDXGIFactory6> dxgiFactory;
    ThrowIfFailed(CreateDXGIFactory2(debug ? DXGI_CREATE_FACTORY_DEBUG : 0u, IID_PPV_ARGS(&dxgiFactory)));
    return dxgiFactory;
}

ComPtr<IDXGIAdapter4> Device::GetAdapter(IDXGIFactory6* dxgiFactory, bool useWarp) {
    if (useWarp) {
        ComPtr<IDXGIAdapter4> result;
        ThrowIfFailed(dxgiFactory->EnumWarpAdapter(IID_PPV_ARGS(&result)));
        return result;
    }

    // DXGI 1.6+: prefer the high-performance discrete GPU
    ComPtr<IDXGIAdapter1> adapter;
    if (SUCCEEDED(
            dxgiFactory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)))) {
        DXGI_ADAPTER_DESC1 desc;
        ThrowIfFailed(adapter->GetDesc1(&desc));
        if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
            SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, __uuidof(ID3D12Device), nullptr))) {
            ComPtr<IDXGIAdapter4> result;
            ThrowIfFailed(adapter.As(&result));
            return result;
        }
    }

    // Fallback: manually enumerate and pick the adapter with the most video memory
    SIZE_T maxDedicatedVideoMemory{};
    ComPtr<IDXGIAdapter4> selectedAdapter;
    for (UINT i{}; dxgiFactory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc;
        ThrowIfFailed(adapter->GetDesc1(&desc));
        if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
            SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, __uuidof(ID3D12Device), nullptr)) &&
            desc.DedicatedVideoMemory > maxDedicatedVideoMemory) {
            maxDedicatedVideoMemory = desc.DedicatedVideoMemory;
            ThrowIfFailed(adapter.As(&selectedAdapter));
        }
    }

    return selectedAdapter;
}

Device::Device(const DeviceDesc& desc)
    : m_DebugOptions(EnableDeviceDebugFeatures(desc.Debug)),
      m_DxgiFactory(CreateDXGIFactory(m_DebugOptions.DebugLayer)) {
    ComPtr<IDXGIAdapter4> adapter = GetAdapter(m_DxgiFactory.Get(), desc.UseWARP);
    ThrowIfFailed(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&m_Device)));
    ConfigureDeviceDebugMessages(m_Device.Get(), m_DebugOptions);
    GE_CORE_INFO("D3D12 debug features: {}", ToString(m_DebugOptions));

    m_RtvDescriptorHeap = DescriptorHeap(*this, {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 128, D3D12_DESCRIPTOR_HEAP_FLAG_NONE});
    m_DsvDescriptorHeap = DescriptorHeap(*this, {D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 32, D3D12_DESCRIPTOR_HEAP_FLAG_NONE});
    m_ShaderResourceDescriptorHeap = DescriptorHeap(
        *this, {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1024, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE});
}

Device::~Device() {
    m_RtvDescriptorHeap = DescriptorHeap{};
    m_DsvDescriptorHeap = DescriptorHeap{};
    m_ShaderResourceDescriptorHeap = DescriptorHeap{};
    m_Device.Reset();
    m_DxgiFactory.Reset();
    ReportLiveObjects(m_DebugOptions);
}

bool Device::IsDeviceRemoved() const noexcept {
    const HRESULT hr{m_Device->GetDeviceRemovedReason()};
    if (FAILED(hr)) {
        wchar_t buf[64];
        swprintf_s(buf, L"Device removed: 0x%08X\n", static_cast<unsigned>(hr));
        ::OutputDebugStringW(buf);
        return true;
    }
    return false;
}

void Device::SetDescriptorHeaps(CommandList& commandList) {
    ID3D12DescriptorHeap* heaps[] = {m_ShaderResourceDescriptorHeap.Get()};
    commandList.GetHandle()->SetDescriptorHeaps(static_cast<UINT>(std::size(heaps)), heaps);
}

} // namespace GEngine
