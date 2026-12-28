#include "PCH.hpp"

#include "AssetManager.hpp"

#include "Core/Utility/Image.hpp"
#include "Core/Utility/MipsGenerator.hpp"
#include "Core/Utility/Timer.hpp"
#include "ModelLoader.hpp"

namespace GEngine {

namespace {

[[nodiscard]] std::expected<Image, std::string> DecodeImage(const TextureSource& source) {
    if (const auto* path = std::get_if<std::filesystem::path>(&source.Data))
        return Image::Load(*path, source.IsSRGB);
    return Image::Decode(std::get<std::vector<uint8_t>>(source.Data), source.IsSRGB);
}

[[nodiscard]] std::optional<LoadedModel> DecodeTextures(Model model, const std::stop_token& stopToken) {
    std::vector<std::vector<Image>> textureMips;
    textureMips.reserve(model.Textures.size());
    for (const TextureSource& source : model.Textures) {
        if (stopToken.stop_requested())
            return std::nullopt;

        std::expected<Image, std::string> image = DecodeImage(source);
        if (!image) {
            GE_CORE_ERROR("Failed to load model texture: {}", image.error());
            return std::nullopt;
        }
        textureMips.push_back(GenerateMips(std::move(*image)));
    }
    return LoadedModel{.Model = std::move(model), .TextureMips = std::move(textureMips)};
}

} // namespace

AssetManager::~AssetManager() {
    m_StopSource.request_stop();
}

[[nodiscard]] ModelHandle AssetManager::LoadModel(const std::filesystem::path& path) {
    std::lock_guard lock{m_Mutex};
    auto it = m_PathToHandle.find(path);
    if (it != m_PathToHandle.end())
        return it->second;

    ModelHandle handle{m_NextModelId++};
    m_PathToHandle[path] = handle;
    std::future<std::optional<LoadedModel>> loadFuture = std::async(
        std::launch::async, [this, path, stopToken = m_StopSource.get_token()]() -> std::optional<LoadedModel> {
            // const std::filesystem::path cacheFile = path.filename().replace_extension(".gemb");
            // Timer cacheTimer;
            // if (auto cached = m_AssetCache.LoadBinaryModel(cacheFile); cached.has_value()) {
            //     const float cacheMs = cacheTimer.Elapsed<std::milli>();
            //     GE_CORE_INFO("Loaded {} from binary cache in {:.2f} ms", cacheFile.string(), cacheMs);
            //     return cached.value();
            // }

            Timer importTimer;
            ModelLoader modelLoader(path);
            std::expected<Model, std::string> result = modelLoader.Load();
            if (!result.has_value()) {
                GE_CORE_ERROR("Failed to load model {}: {}", path.string(), result.error());
                return std::nullopt;
            }
            const float importMs = importTimer.Elapsed<std::milli>();
            GE_CORE_INFO("Loaded {} with assimp in {:.2f} ms", path.string(), importMs);

            // m_AssetCache.SaveBinaryModel(cacheFile, *result);
            return DecodeTextures(std::move(*result), stopToken);
        });
    m_LoadingModels[handle.Id] = std::move(loadFuture);
    return handle;
}

[[nodiscard]] ModelHandle AssetManager::AddModel(Model model) {
    if (model.Materials.empty())
        model.Materials.emplace_back();

    std::lock_guard lock{m_Mutex};
    ModelHandle handle{m_NextModelId++};
    m_LoadingModels[handle.Id] =
        std::async(std::launch::async, [model = std::move(model), stopToken = m_StopSource.get_token()]() mutable {
            return DecodeTextures(std::move(model), stopToken);
        });
    return handle;
}

std::optional<LoadedModel> AssetManager::TakeModel(ModelHandle handle) {
    std::lock_guard lock{m_Mutex};
    auto it = m_LoadingModels.find(handle.Id);
    if (it == m_LoadingModels.end())
        return std::nullopt;
    if (it->second.wait_for(std::chrono::seconds{0}) != std::future_status::ready)
        return std::nullopt;

    std::optional<LoadedModel> model = it->second.get();
    m_LoadingModels.erase(it);
    return model;
}

} // namespace GEngine
