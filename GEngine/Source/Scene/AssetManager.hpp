#pragma once

// #include "AssetCache.hpp"
#include "Core/Utility/Defines.hpp"
#include "Model.hpp"
#include "Rendering/Components.hpp"

#include <filesystem>
#include <future>
#include <mutex>
#include <optional>
#include <stop_token>
#include <unordered_map>

namespace GEngine {

class AssetManager {
  public:
    AssetManager() = default;
    ~AssetManager();

    GE_NO_COPY_NO_MOVE(AssetManager)

    [[nodiscard]] ModelHandle LoadModel(const std::filesystem::path& path);
    [[nodiscard]] ModelHandle AddModel(Model model);
    [[nodiscard]] std::optional<LoadedModel> TakeModel(ModelHandle handle);

  private:
    uint32_t m_NextModelId{1u};
    std::unordered_map<std::filesystem::path, ModelHandle> m_PathToHandle;
    std::unordered_map<uint32_t, std::future<std::optional<LoadedModel>>> m_LoadingModels;

    // AssetCache m_AssetCache{"AssetCache"};

    std::mutex m_Mutex{};
    std::stop_source m_StopSource;
};

} // namespace GEngine
