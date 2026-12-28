#pragma once

#include "Core/Utility/Defines.hpp"
#include "DescriptorHeap.hpp"
#include "DeviceDebug.hpp"

namespace GEngine {

class CommandList;

struct DeviceDesc {
    bool UseWARP{};
    DeviceDebugOptions Debug{};
};

class Device {
  public:
    explicit Device(const DeviceDesc& desc);
    ~Device();

    GE_NO_COPY_NO_MOVE(Device)

    [[nodiscard]] ID3D12Device8* Get() const noexcept { return m_Device.Get(); }
    [[nodiscard]] IDXGIFactory6* GetFactory() const noexcept { return m_DxgiFactory.Get(); }
    [[nodiscard]] DescriptorHeap& GetRtvDescriptorHeap() noexcept { return m_RtvDescriptorHeap; }
    [[nodiscard]] DescriptorHeap& GetDsvDescriptorHeap() noexcept { return m_DsvDescriptorHeap; }
    [[nodiscard]] DescriptorHeap& GetShaderResourceDescriptorHeap() noexcept { return m_ShaderResourceDescriptorHeap; }

    [[nodiscard]] bool IsDeviceRemoved() const noexcept;

    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D12CommandAllocator> CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE type);

    void SetDescriptorHeaps(CommandList& commandList);
    void LogDebugMessages() const { m_Debug.LogMessages(); }

  private:
    static Microsoft::WRL::ComPtr<IDXGIFactory6> CreateDXGIFactory(bool debug);
    static Microsoft::WRL::ComPtr<IDXGIAdapter4> GetAdapter(IDXGIFactory6* dxgiFactory, bool useWarp);

    DeviceDebug m_Debug;
    Microsoft::WRL::ComPtr<IDXGIFactory6> m_DxgiFactory;
    Microsoft::WRL::ComPtr<ID3D12Device8> m_Device;

    DescriptorHeap m_RtvDescriptorHeap{};
    DescriptorHeap m_DsvDescriptorHeap{};
    DescriptorHeap m_ShaderResourceDescriptorHeap{};
};

} // namespace GEngine
