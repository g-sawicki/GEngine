#include "PCH.hpp"

#include "Image.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb_image_resize2.h>

namespace GEngine {

std::expected<Image, std::string> Image::Load(const std::filesystem::path& path) {
    const bool isHdr = stbi_is_hdr(path.string().c_str()) != 0;

    int width, height, channels;
    void* data = isHdr ? static_cast<void*>(stbi_loadf(path.string().c_str(), &width, &height, &channels, 4))
                       : static_cast<void*>(stbi_load(path.string().c_str(), &width, &height, &channels, 4));
    if (!data)
        return std::unexpected(std::format("Failed to load image: {} ({})", path.string(), stbi_failure_reason()));

    Image image;
    image.AdoptDecoded(data, static_cast<uint32_t>(width), static_cast<uint32_t>(height), isHdr);
    return image;
}

std::expected<Image, std::string> Image::Decode(const std::span<const uint8_t> bytes) {
    const int size = static_cast<int>(bytes.size());
    const bool isHdr = stbi_is_hdr_from_memory(bytes.data(), size) != 0;

    int width, height, channels;
    void* decoded = isHdr
                        ? static_cast<void*>(stbi_loadf_from_memory(bytes.data(), size, &width, &height, &channels, 4))
                        : static_cast<void*>(stbi_load_from_memory(bytes.data(), size, &width, &height, &channels, 4));
    if (!decoded)
        return std::unexpected(std::format("Failed to decode in-memory image ({})", stbi_failure_reason()));

    Image image;
    image.AdoptDecoded(decoded, static_cast<uint32_t>(width), static_cast<uint32_t>(height), isHdr);
    return image;
}

void Image::AdoptDecoded(void* decoded, uint32_t width, uint32_t height, bool isHdr) {
    m_Width = width;
    m_Height = height;
    m_Format = isHdr ? DXGI_FORMAT_R32G32B32A32_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;

    const size_t bytesPerPixel = isHdr ? sizeof(float) * 4 : 4;
    const auto* pixels = static_cast<const uint8_t*>(decoded);
    m_Data.assign(pixels, pixels + (static_cast<size_t>(m_Width) * m_Height * bytesPerPixel));
    stbi_image_free(decoded);
}

Image Image::FromRGBA8(const void* data, uint32_t width, uint32_t height) {
    const auto* bytes = static_cast<const uint8_t*>(data);
    Image image;
    image.m_Width = width;
    image.m_Height = height;
    image.m_Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    image.m_Data.assign(bytes, bytes + (static_cast<size_t>(width) * height * 4));
    return image;
}

Image Image::Shrink(const Image& image, const bool isSRGB) {
    assert(image.m_Format == DXGI_FORMAT_R8G8B8A8_UNORM);

    Image shrunk;
    shrunk.m_Width = std::max(1u, image.m_Width / 2);
    shrunk.m_Height = std::max(1u, image.m_Height / 2);
    shrunk.m_Format = image.m_Format;
    shrunk.m_Data.resize(static_cast<size_t>(shrunk.m_Width) * shrunk.m_Height * 4);

    const auto resize = isSRGB ? stbir_resize_uint8_srgb : stbir_resize_uint8_linear;
    const stbir_pixel_layout layout = isSRGB ? STBIR_RGBA : STBIR_4CHANNEL;
    if (!resize(image.m_Data.data(), static_cast<int>(image.m_Width), static_cast<int>(image.m_Height), 0,
                shrunk.m_Data.data(), static_cast<int>(shrunk.m_Width), static_cast<int>(shrunk.m_Height), 0, layout))
        throw std::runtime_error("Failed to shrink image");

    return shrunk;
}

} // namespace GEngine
