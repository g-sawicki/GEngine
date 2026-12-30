#include "PCH.hpp"

#include "Texture.hpp"

#include "D3D12Common.hpp"
#include "Device.hpp"

#include <limits>
#include <utility>

namespace GEngine {

namespace {

[[nodiscard]] constexpr TextureFormatInfo GetTextureFormatInfo(DXGI_FORMAT format) noexcept {
    switch (format) {
    case DXGI_FORMAT_D16_UNORM:
        return {DXGI_FORMAT_R16_TYPELESS, DXGI_FORMAT_R16_UNORM, DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_D16_UNORM};
    case DXGI_FORMAT_D24_UNORM_S8_UINT:
        return {DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_R24_UNORM_X8_TYPELESS, DXGI_FORMAT_UNKNOWN,
                DXGI_FORMAT_D24_UNORM_S8_UINT};
    case DXGI_FORMAT_D32_FLOAT:
        return {DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_D32_FLOAT};
    case DXGI_FORMAT_D32_FLOAT_S8X24_UINT:
        return {DXGI_FORMAT_R32G8X24_TYPELESS, DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS, DXGI_FORMAT_UNKNOWN,
                DXGI_FORMAT_D32_FLOAT_S8X24_UINT};
    default:
        return {format, format, format, DXGI_FORMAT_UNKNOWN};
    }
}

} // namespace

Texture::Texture(Texture&& other) noexcept
    : m_Resource(std::move(other.m_Resource)), m_Desc(std::exchange(other.m_Desc, {})),
      m_RtvIndices(std::move(other.m_RtvIndices)), m_DsvIndices(std::move(other.m_DsvIndices)),
      m_UavIndices(std::move(other.m_UavIndices)), m_SrvIndex(std::exchange(other.m_SrvIndex, INVALID_BINDLESS_INDEX)),
      m_CubeFacesSRVIndex(std::exchange(other.m_CubeFacesSRVIndex, INVALID_BINDLESS_INDEX)),
      m_Device(std::exchange(other.m_Device, nullptr)) {}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        Reset();
        m_Resource = std::move(other.m_Resource);
        m_Desc = std::exchange(other.m_Desc, {});
        m_RtvIndices = std::move(other.m_RtvIndices);
        m_DsvIndices = std::move(other.m_DsvIndices);
        m_UavIndices = std::move(other.m_UavIndices);
        m_SrvIndex = std::exchange(other.m_SrvIndex, INVALID_BINDLESS_INDEX);
        m_CubeFacesSRVIndex = std::exchange(other.m_CubeFacesSRVIndex, INVALID_BINDLESS_INDEX);
        m_Device = std::exchange(other.m_Device, nullptr);
    }
    return *this;
}

Texture::~Texture() {
    Reset();
}

Texture::Texture(Device& device, const TextureDesc& desc) {
    Create(device, desc);
}

Texture Texture::WrapSwapChainBuffer(Device& device, ID3D12Resource* resource) {
    assert(resource);
    const D3D12_RESOURCE_DESC resourceDesc = resource->GetDesc();
    if (resourceDesc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || resourceDesc.DepthOrArraySize != 1 ||
        resourceDesc.MipLevels != 1 || resourceDesc.SampleDesc.Count != 1 ||
        (resourceDesc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) == 0 ||
        resourceDesc.Width > std::numeric_limits<uint32_t>::max()) {
        throw std::invalid_argument("The swap-chain buffer has an unsupported resource description.");
    }

    Texture texture;
    texture.m_Resource = resource;
    texture.m_Desc.Width = static_cast<uint32_t>(resourceDesc.Width);
    texture.m_Desc.Height = resourceDesc.Height;
    texture.m_Desc.DepthOrArraySize = resourceDesc.DepthOrArraySize;
    texture.m_Desc.MipCount = resourceDesc.MipLevels;
    texture.m_Desc.Format = resourceDesc.Format;
    texture.m_Desc.Usage = TextureUsage::RenderTarget;
    texture.m_Desc.InitialState = D3D12_RESOURCE_STATE_PRESENT;
    texture.m_Device = &device;
    texture.CreateRenderTargetViews();
    return texture;
}

void Texture::Create(Device& device, const TextureDesc& desc) {
    Reset();
    assert(!desc.IsCubeMap || desc.DepthOrArraySize == kCubeFaceCount);

    // Flags
    D3D12_RESOURCE_FLAGS flags{D3D12_RESOURCE_FLAG_NONE};
    if (HasUsage(desc.Usage, TextureUsage::RenderTarget))
        flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    if (HasUsage(desc.Usage, TextureUsage::DepthStencil)) {
        flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        if (!HasUsage(desc.Usage, TextureUsage::ShaderResource))
            flags |= D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE;
    }
    if (HasUsage(desc.Usage, TextureUsage::UnorderedAccess))
        flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    const TextureFormatInfo formatInfo = GetTextureFormatInfo(desc.Format);
    D3D12_CLEAR_VALUE clearValue = desc.ClearValue;
    const D3D12_CLEAR_VALUE* pClearValue{};
    if (HasUsage(desc.Usage, TextureUsage::RenderTarget) || HasUsage(desc.Usage, TextureUsage::DepthStencil)) {
        DXGI_FORMAT format =
            HasUsage(desc.Usage, TextureUsage::DepthStencil) ? formatInfo.DepthStencil : formatInfo.RenderTarget;
        if (clearValue.Format == DXGI_FORMAT_UNKNOWN) {
            clearValue.Format = format;
        } else {
            assert(clearValue.Format == format);
        }
        pClearValue = &clearValue;
    }

    const CD3DX12_HEAP_PROPERTIES heapProps{D3D12_HEAP_TYPE_DEFAULT};
    const CD3DX12_RESOURCE_DESC resourceDesc{CD3DX12_RESOURCE_DESC::Tex2D(
        formatInfo.Resource, static_cast<UINT64>(desc.Width), static_cast<UINT>(desc.Height), desc.DepthOrArraySize,
        desc.MipCount, 1, 0, flags)};
    ThrowIfFailed(device.Get()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                                                        desc.InitialState, pClearValue, IID_PPV_ARGS(&m_Resource)));

    m_Desc = desc;
    m_Device = &device;

    CreateShaderResourceViews();
    CreateUnorderedAccessViews();
    CreateRenderTargetViews();
    CreateDepthStencilViews();
}

D3D12_CPU_DESCRIPTOR_HANDLE Texture::GetRtvHandle(uint16_t arraySlice) const {
    assert(m_Device != nullptr);
    return m_Device->GetRtvDescriptorHeap().GetCpuHandle(m_RtvIndices.at(arraySlice));
}

D3D12_CPU_DESCRIPTOR_HANDLE Texture::GetDsvHandle(uint16_t arraySlice) const {
    assert(m_Device != nullptr);
    return m_Device->GetDsvDescriptorHeap().GetCpuHandle(m_DsvIndices.at(arraySlice));
}

void Texture::CreateShaderResourceViews() {
    if (!HasUsage(m_Desc.Usage, TextureUsage::ShaderResource))
        return;

    const TextureFormatInfo formatInfo = GetTextureFormatInfo(m_Desc.Format);
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{
        .Format = formatInfo.ShaderResource,
        .Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
    };

    auto& descriptorHeap = m_Device->GetShaderResourceDescriptorHeap();
    const auto createView = [&] {
        const uint32_t index = descriptorHeap.Allocate();
        m_Device->Get()->CreateShaderResourceView(m_Resource.Get(), &srvDesc, descriptorHeap.GetCpuHandle(index));
        return index;
    };

    if (m_Desc.IsCubeMap) {
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
        srvDesc.TextureCube = {.MostDetailedMip = 0, .MipLevels = m_Desc.MipCount, .ResourceMinLODClamp = 0.0f};
        m_SrvIndex = createView();
    }

    if (m_Desc.DepthOrArraySize > 1) {
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
        srvDesc.Texture2DArray = {.MostDetailedMip = 0,
                                  .MipLevels = m_Desc.MipCount,
                                  .FirstArraySlice = 0,
                                  .ArraySize = m_Desc.DepthOrArraySize,
                                  .PlaneSlice = 0,
                                  .ResourceMinLODClamp = 0.0f};
    } else {
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D = {
            .MostDetailedMip = 0, .MipLevels = m_Desc.MipCount, .PlaneSlice = 0, .ResourceMinLODClamp = 0.0f};
    }

    (m_Desc.IsCubeMap ? m_CubeFacesSRVIndex : m_SrvIndex) = createView();
}

void Texture::CreateUnorderedAccessViews() {
    if (!HasUsage(m_Desc.Usage, TextureUsage::UnorderedAccess))
        return;

    const TextureFormatInfo formatInfo = GetTextureFormatInfo(m_Desc.Format);
    D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc{.Format = formatInfo.ShaderResource};
    if (m_Desc.DepthOrArraySize > 1) {
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uavDesc.Texture2DArray = {
            .MipSlice = 0, .FirstArraySlice = 0, .ArraySize = m_Desc.DepthOrArraySize, .PlaneSlice = 0};
    } else {
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
        uavDesc.Texture2D = {.MipSlice = 0, .PlaneSlice = 0};
    }

    auto& descriptorHeap = m_Device->GetShaderResourceDescriptorHeap();
    m_UavIndices.reserve(m_Desc.MipCount);
    for (uint16_t mip{}; mip < m_Desc.MipCount; ++mip) {
        if (m_Desc.DepthOrArraySize > 1)
            uavDesc.Texture2DArray.MipSlice = mip;
        else
            uavDesc.Texture2D.MipSlice = mip;
        const uint32_t index = descriptorHeap.Allocate();
        m_UavIndices.push_back(index);
        const D3D12_CPU_DESCRIPTOR_HANDLE handle = descriptorHeap.GetCpuHandle(index);
        m_Device->Get()->CreateUnorderedAccessView(m_Resource.Get(), nullptr, &uavDesc, handle);
    }
}

void Texture::CreateRenderTargetViews() {
    if (!HasUsage(m_Desc.Usage, TextureUsage::RenderTarget))
        return;

    assert(m_Device != nullptr);

    const TextureFormatInfo formatInfo = GetTextureFormatInfo(m_Desc.Format);
    auto& rtvDescriptorHeap = m_Device->GetRtvDescriptorHeap();
    m_RtvIndices.reserve(m_Desc.DepthOrArraySize);

    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{
        .Format = formatInfo.RenderTarget,
        .ViewDimension =
            (m_Desc.DepthOrArraySize > 1) ? D3D12_RTV_DIMENSION_TEXTURE2DARRAY : D3D12_RTV_DIMENSION_TEXTURE2D,
    };

    for (uint32_t slice{}; slice < m_Desc.DepthOrArraySize; ++slice) {
        if (m_Desc.DepthOrArraySize > 1)
            rtvDesc.Texture2DArray = {.MipSlice = 0, .FirstArraySlice = slice, .ArraySize = 1, .PlaneSlice = 0};
        else
            rtvDesc.Texture2D = {.MipSlice = 0, .PlaneSlice = 0};
        const uint32_t index = rtvDescriptorHeap.Allocate();
        m_RtvIndices.push_back(index);
        const D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvDescriptorHeap.GetCpuHandle(index);
        m_Device->Get()->CreateRenderTargetView(m_Resource.Get(), &rtvDesc, rtvHandle);
    }
}

void Texture::CreateDepthStencilViews() {
    if (!HasUsage(m_Desc.Usage, TextureUsage::DepthStencil))
        return;

    const TextureFormatInfo formatInfo = GetTextureFormatInfo(m_Desc.Format);
    auto& descriptorHeap = m_Device->GetDsvDescriptorHeap();
    m_DsvIndices.reserve(m_Desc.DepthOrArraySize);

    D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{
        .Format = formatInfo.DepthStencil,
        .ViewDimension =
            (m_Desc.DepthOrArraySize > 1) ? D3D12_DSV_DIMENSION_TEXTURE2DARRAY : D3D12_DSV_DIMENSION_TEXTURE2D,
    };

    for (uint16_t slice{}; slice < m_Desc.DepthOrArraySize; ++slice) {
        if (m_Desc.DepthOrArraySize > 1)
            dsvDesc.Texture2DArray = {.MipSlice = 0, .FirstArraySlice = slice, .ArraySize = 1};
        else
            dsvDesc.Texture2D = {.MipSlice = 0};
        const uint32_t index = descriptorHeap.Allocate();
        m_DsvIndices.push_back(index);
        const D3D12_CPU_DESCRIPTOR_HANDLE handle = descriptorHeap.GetCpuHandle(index);
        m_Device->Get()->CreateDepthStencilView(m_Resource.Get(), &dsvDesc, handle);
    }
}

void Texture::Reset() noexcept {
    ReleaseDescriptors();
    m_Resource.Reset();
    m_Desc = {};
}

void Texture::ReleaseDescriptors() noexcept {
    if (m_Device != nullptr) {
        auto& rtvDescriptorHeap = m_Device->GetRtvDescriptorHeap();
        for (const uint32_t index : m_RtvIndices)
            rtvDescriptorHeap.Deallocate(index);

        auto& dsvDescriptorHeap = m_Device->GetDsvDescriptorHeap();
        for (const uint32_t index : m_DsvIndices)
            dsvDescriptorHeap.Deallocate(index);

        auto& shaderResourceDescriptorHeap = m_Device->GetShaderResourceDescriptorHeap();
        if (m_SrvIndex != INVALID_BINDLESS_INDEX)
            shaderResourceDescriptorHeap.Deallocate(m_SrvIndex);
        if (m_CubeFacesSRVIndex != INVALID_BINDLESS_INDEX)
            shaderResourceDescriptorHeap.Deallocate(m_CubeFacesSRVIndex);
        for (const uint32_t index : m_UavIndices)
            shaderResourceDescriptorHeap.Deallocate(index);
    }
    m_RtvIndices.clear();
    m_DsvIndices.clear();
    m_UavIndices.clear();
    m_SrvIndex = INVALID_BINDLESS_INDEX;
    m_CubeFacesSRVIndex = INVALID_BINDLESS_INDEX;
    m_Device = nullptr;
}

} // namespace GEngine
