#pragma once

#include "Core/Utility/Defines.hpp"
#include "Interop/Material.h"
#include "Rendering/Components.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace GEngine {

class Device;
class Image;
class Texture;
class UploadEngine;
struct LoadedModel;
struct Mesh;
struct TextureSource;

class GpuResourceCache {
  public:
    GpuResourceCache(Device& device, UploadEngine& uploads);

    GE_NO_COPY_NO_MOVE(GpuResourceCache)

    [[nodiscard]] MeshGPU StageMesh(const Mesh& mesh);
    void StageModel(const LoadedModel& loadedModel, uint32_t cpuModelId);

    [[nodiscard]] const GpuModel* FindModel(uint32_t cpuModelId) const noexcept;
    [[nodiscard]] std::span<const MaterialData> GetMaterials() const noexcept { return m_Materials; }

  private:
    void EnsureDefaultTextures();
    std::shared_ptr<Texture> GetOrCreateTexture(const TextureSource& source, std::span<const Image> mips);
    std::shared_ptr<Texture> CreateTexture(std::span<const Image> mips);

    Device& m_Device;
    UploadEngine& m_UploadEngine;

    std::unordered_map<uint32_t, GpuModel> m_Models;
    std::vector<MaterialData> m_Materials;
    // Keyed by "<path>#<srgb|linear>"; dedups texture uploads across models.
    std::unordered_map<std::string, std::shared_ptr<Texture>> m_Textures;

    std::shared_ptr<Texture> m_DefaultWhite;
    std::shared_ptr<Texture> m_DefaultNormal;
};

} // namespace GEngine
