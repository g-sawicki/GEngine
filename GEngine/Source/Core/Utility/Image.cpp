#include "PCH.hpp"

#include "Image.hpp"

#include <cstring>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb_image_resize2.h>

namespace GEngine {

namespace {

using FormatTable = D3D12_PROPERTY_LAYOUT_FORMAT_TABLE;
using STBPixels = std::unique_ptr<void, decltype(&stbi_image_free)>;

[[nodiscard]] DXGI_FORMAT PickFormat(const bool isHDR, const bool isSRGB) noexcept {
    if (isHDR)
        return DXGI_FORMAT_R32G32B32A32_FLOAT;
    return isSRGB ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
}

} // namespace

Image::Image(const uint32_t width, const uint32_t height, const DXGI_FORMAT format)
    : m_Data(static_cast<size_t>(width) * height * FormatTable::GetBitsPerUnit(format) / 8), m_Width(width),
      m_Height(height), m_Format(format) {}

std::expected<Image, std::string> Image::Load(const std::filesystem::path& path, const bool isSRGB) {
    const std::string file = path.string();
    const bool isHDR = stbi_is_hdr(file.c_str()) != 0;

    int width, height, channels;
    const auto decode = [&](const auto stbiLoad) {
        return STBPixels{stbiLoad(file.c_str(), &width, &height, &channels, 4), stbi_image_free};
    };
    const STBPixels pixels = isHDR ? decode(stbi_loadf) : decode(stbi_load);
    if (!pixels)
        return std::unexpected(std::format("Failed to load image: {} ({})", file, stbi_failure_reason()));

    return FromPixels(pixels.get(), static_cast<uint32_t>(width), static_cast<uint32_t>(height),
                      PickFormat(isHDR, isSRGB));
}

std::expected<Image, std::string> Image::Decode(const std::span<const uint8_t> bytes, const bool isSRGB) {
    const int size = static_cast<int>(bytes.size());
    const bool isHDR = stbi_is_hdr_from_memory(bytes.data(), size) != 0;

    int width, height, channels;
    const auto decode = [&](const auto stbiLoad) {
        return STBPixels{stbiLoad(bytes.data(), size, &width, &height, &channels, 4), stbi_image_free};
    };
    const STBPixels pixels = isHDR ? decode(stbi_loadf_from_memory) : decode(stbi_load_from_memory);
    if (!pixels)
        return std::unexpected(std::format("Failed to decode in-memory image ({})", stbi_failure_reason()));

    return FromPixels(pixels.get(), static_cast<uint32_t>(width), static_cast<uint32_t>(height),
                      PickFormat(isHDR, isSRGB));
}

Image Image::FromPixels(const void* data, const uint32_t width, const uint32_t height, const DXGI_FORMAT format) {
    Image image{width, height, format};
    std::memcpy(image.m_Data.data(), data, image.m_Data.size());
    return image;
}

Image Image::Shrink(const Image& image) {
    stbir_pixel_layout layout{STBIR_4CHANNEL};
    stbir_datatype dataType{};
    stbir_filter filter{STBIR_FILTER_DEFAULT};
    switch (image.m_Format) {
    case DXGI_FORMAT_R8G8B8A8_UNORM:
        dataType = STBIR_TYPE_UINT8;
        break;
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
        layout = STBIR_RGBA;
        dataType = STBIR_TYPE_UINT8_SRGB;
        break;
    case DXGI_FORMAT_R32G32B32A32_FLOAT:
        filter = STBIR_FILTER_BOX;
        dataType = STBIR_TYPE_FLOAT;
        break;
    default:
        throw std::invalid_argument("Image format can't be shrunk");
    }

    Image shrunk{std::max(1u, image.m_Width / 2), std::max(1u, image.m_Height / 2), image.m_Format};
    if (!stbir_resize(image.m_Data.data(), static_cast<int>(image.m_Width), static_cast<int>(image.m_Height), 0,
                      shrunk.m_Data.data(), static_cast<int>(shrunk.m_Width), static_cast<int>(shrunk.m_Height), 0,
                      layout, dataType, STBIR_EDGE_CLAMP, filter))
        throw std::runtime_error("Failed to shrink image");

    return shrunk;
}

} // namespace GEngine
