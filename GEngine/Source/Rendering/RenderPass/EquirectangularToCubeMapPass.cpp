#include "PCH.hpp"

#include "EquirectangularToCubeMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/EquirectangularToCubeMap.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

EquirectangularToCubeMapPass::EquirectangularToCubeMapPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/equirectangular_to_cubemap_cs.cso")) {}

void EquirectangularToCubeMapPass::Dispatch(CommandList& commandList, const EquirectangularToCubeMapInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const EquirectangularToCubeMapConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
    };

    const UINT groupCount = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<EquirectangularToCubeMapConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
