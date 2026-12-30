#include "PCH.hpp"

#include "SwapChain.hpp"

#include "CommandQueue.hpp"
#include "D3D12Common.hpp"
#include "Device.hpp"

namespace GEngine {

using namespace Microsoft::WRL;

bool SwapChain::CheckTearingSupport(IDXGIFactory5* factory) {
    BOOL allowTearing{FALSE};
    if (FAILED(factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing))))
        return false;
    return allowTearing == TRUE;
}

SwapChain::SwapChain(Device& device, HWND hWnd, CommandQueue& commandQueue, uint32_t width, uint32_t height,
                     uint32_t bufferCount)
    : m_Device(device), m_Width(width), m_Height(height), m_TearingSupported(CheckTearingSupport(device.GetFactory())) {
    IDXGIFactory6* const factory{device.GetFactory()};

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc{
        .Width = width,
        .Height = height,
        .Format = BackBufferFormat,
        .Stereo = FALSE,
        .SampleDesc = {.Count = 1, .Quality = 0},
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount = bufferCount,
        .Scaling = DXGI_SCALING_NONE,
        .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
        .AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED,
        .Flags = m_TearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u,
    };

    ComPtr<IDXGISwapChain1> swapChain1;
    ThrowIfFailed(
        factory->CreateSwapChainForHwnd(commandQueue.GetHandle(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1));

    // Disable the Alt+Enter fullscreen toggle feature. Switching to fullscreen will be handled manually.
    ThrowIfFailed(factory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER));

    ThrowIfFailed(swapChain1.As(&m_SwapChain));

    RetrieveBackBuffers();
}

void SwapChain::OnResize(uint32_t width, uint32_t height) {
    m_Width = std::max(1u, width);
    m_Height = std::max(1u, height);

    for (uint32_t i{}; i < NumFrames; ++i) {
        m_BackBuffers[i].Reset();
    }

    DXGI_SWAP_CHAIN_DESC swapChainDesc{};
    ThrowIfFailed(m_SwapChain->GetDesc(&swapChainDesc));
    ThrowIfFailed(
        m_SwapChain->ResizeBuffers(NumFrames, m_Width, m_Height, swapChainDesc.BufferDesc.Format, swapChainDesc.Flags));

    RetrieveBackBuffers();
}

void SwapChain::RetrieveBackBuffers() {
    for (uint32_t i{}; i < NumFrames; ++i) {
        ComPtr<ID3D12Resource> backBuffer;
        ThrowIfFailed(m_SwapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffer)));
        m_BackBuffers[i] = Texture::WrapSwapChainBuffer(m_Device, backBuffer.Get());
    }
}

void SwapChain::Present() {
    // DXGI requires syncInterval == 0 for DXGI_PRESENT_ALLOW_TEARING, so tearing only applies without vsync.
    const UINT syncInterval{m_VSync || !m_TearingSupported ? 1u : 0u};
    const UINT presentFlags{!m_VSync && m_TearingSupported ? DXGI_PRESENT_ALLOW_TEARING : 0u};
    const HRESULT result{m_SwapChain->Present(syncInterval, presentFlags)};
    if (result == DXGI_ERROR_DEVICE_REMOVED || result == DXGI_ERROR_DEVICE_RESET)
        ThrowIfFailed(m_Device.Get()->GetDeviceRemovedReason());
    ThrowIfFailed(result);
}

} // namespace GEngine
