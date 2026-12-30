#include "PCH.hpp"

#include "MotionVectorsResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/MotionVectorsResolve.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

MotionVectorsResolvePass::MotionVectorsResolvePass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/motion_vectors_resolve_cs.cso")) {}

void MotionVectorsResolvePass::Dispatch(CommandList& commandList, const MotionVectorsResolveInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const MotionVectorsResolveConstants constants{
        .DepthIndex = inputs.Depth.GetSrvIndex(),
        .MotionVectorsIndex = inputs.MotionVectors.GetUavIndex(),
    };

    const UINT groupCountX = DivideRoundUp(inputs.MotionVectors.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.MotionVectors.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<MotionVectorsResolveConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
