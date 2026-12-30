#include "PCH.hpp"

#include "SSAOPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Core/Utility/MersenneTwister.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/SSAO.h"
#include "Rendering/UploadEngine.hpp"

#include <cmath>

namespace GEngine::RenderPass {

SSAOPass::SSAOPass(Device& device, UploadEngine& uploadEngine)
    : m_PipelineState(CreatePipelineState(device)), m_SampleOffsetsBuffer(CreateSampleOffsetsBuffer(device)),
      m_RandomVectorTexture(CreateRandomVectorTexture(device, uploadEngine)) {}

PipelineState SSAOPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/ssao_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

Buffer SSAOPass::CreateSampleOffsetsBuffer(Device& device) {
    std::vector<DirectX::XMFLOAT4> offsets;
    offsets.reserve(kMaxSamples);

    using RNG = GEngine::MersenneTwister;

    while (offsets.size() < static_cast<size_t>(kMaxSamples)) {
        const float x = RNG::GetRandom(-1.0f, 1.0f);
        const float y = RNG::GetRandom(-1.0f, 1.0f);
        const float z = RNG::GetRandom(0.0f, 1.0f);
        const float distanceSquared = x * x + y * y + z * z;

        if (distanceSquared > 1.0f || distanceSquared <= 0.0f)
            continue;

        const float inverseLength = 1.0f / std::sqrt(distanceSquared);
        offsets.emplace_back(x * inverseLength, y * inverseLength, z * inverseLength, 0.0f);
    }

    Buffer buffer{device, BufferDesc{.Size = sizeof(SampleData),
                                     .HeapType = D3D12_HEAP_TYPE_UPLOAD,
                                     .MiscFlags = BufferMiscFlags::ConstantBuffer}};

    auto* data = static_cast<SampleData*>(buffer.Map());
    std::copy(offsets.begin(), offsets.end(), std::begin(data->SampleOffsets));
    buffer.Unmap();

    return buffer;
}

Texture SSAOPass::CreateRandomVectorTexture(Device& device, UploadEngine& uploadEngine) {
    constexpr size_t kTexelCount = kRandomVectorTextureSize * kRandomVectorTextureSize;
    std::array<DirectX::XMFLOAT4, kTexelCount> randomVectors;

    using RNG = GEngine::MersenneTwister;
    for (DirectX::XMFLOAT4& vector : randomVectors) {
        const float angle = RNG::GetRandom(0.0f, DirectX::XM_2PI);
        vector = {std::cos(angle), std::sin(angle), 0.0f, 0.0f};
    }

    Texture texture{device, TextureDesc{
                                .Width = kRandomVectorTextureSize,
                                .Height = kRandomVectorTextureSize,
                                .Format = DXGI_FORMAT_R32G32B32A32_FLOAT,
                                .Usage = TextureUsage::ShaderResource,
                            }};
    const SubresourceData data{randomVectors.data(), sizeof(DirectX::XMFLOAT4) * kRandomVectorTextureSize};
    uploadEngine.Begin();
    uploadEngine.UploadTexture(texture, {&data, 1});
    uploadEngine.Submit();
    return texture;
}

void SSAOPass::Dispatch(CommandList& commandList, uint32_t normalIndex, uint32_t depthIndex,
                        const Texture& ambientOcclusionTexture, const Buffer& sceneInfoCB,
                        const SSAOSettings& settings) {
    auto* cmdList = commandList.GetHandle();

    SSAOConstants constants{
        .NormalIndex = normalIndex,
        .DepthIndex = depthIndex,
        .RandomVectorIndex = m_RandomVectorTexture.GetSrvIndex(),
        .AmbientOcclusionIndex = ambientOcclusionTexture.GetUavIndex(),
        .SampleRadius = settings.SampleRadius,
    };

    const UINT groupCountX = DivideRoundUp(ambientOcclusionTexture.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(ambientOcclusionTexture.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<SSAOConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, m_SampleOffsetsBuffer.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
