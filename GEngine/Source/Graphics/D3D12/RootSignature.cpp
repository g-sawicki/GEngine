#include "PCH.hpp"

#include "RootSignature.hpp"

#include "D3D12Common.hpp"
#include "Device.hpp"

#include <d3dcompiler.h>

namespace GEngine {

using namespace Microsoft::WRL;

RootSignature::RootSignature(Device& device, const std::filesystem::path& path) {
    ComPtr<ID3DBlob> blob;
    ThrowIfFailed(D3DReadFileToBlob(path.c_str(), &blob));
    ThrowIfFailed(device.Get()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                                    IID_PPV_ARGS(&m_RootSignature)));
}

} // namespace GEngine
