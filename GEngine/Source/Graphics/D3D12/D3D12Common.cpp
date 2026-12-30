#include "PCH.hpp"

#include "D3D12Common.hpp"

namespace GEngine {

void ThrowIfFailed(HRESULT hr, const std::source_location& loc) {
    if (FAILED(hr))
        throw std::runtime_error(
            std::format("{}:{} HRESULT: 0x{:08X}", loc.file_name(), loc.line(), static_cast<unsigned>(hr)));
}

} // namespace GEngine
