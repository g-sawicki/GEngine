#include "PCH.hpp"

#include "MipsGenerator.hpp"

#include "Image.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <utility>

namespace GEngine {

std::vector<Image> GenerateMips(Image image) {
    const uint32_t mipCount = std::bit_width(std::max(image.GetWidth(), image.GetHeight()));

    std::vector<Image> mips;
    mips.reserve(mipCount);
    mips.push_back(std::move(image));
    while (mips.size() < mipCount)
        mips.push_back(Image::Shrink(mips.back()));
    return mips;
}

} // namespace GEngine
