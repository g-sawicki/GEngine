#include "PCH.hpp"

#include "MipsGenerator.hpp"

#include "Image.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace GEngine {

std::vector<Image> GenerateMips(Image image, const bool isSRGB) {
    if (image.GetFormat() != DXGI_FORMAT_R8G8B8A8_UNORM)
        throw std::invalid_argument("Mips can only be generated for RGBA8 images");

    const uint32_t mipCount = std::bit_width(std::max(image.GetWidth(), image.GetHeight()));

    std::vector<Image> mips;
    mips.reserve(mipCount);
    mips.push_back(std::move(image));
    while (mips.size() < mipCount)
        mips.push_back(Image::Shrink(mips.back(), isSRGB));
    return mips;
}

} // namespace GEngine
