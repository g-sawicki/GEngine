#include "PCH.hpp"

#include "DrawMesh.hpp"

#include "Graphics/D3D12/CommandList.hpp"
#include "Rendering/Components.hpp"

namespace GEngine {

void DrawMesh(CommandList& commandList, const MeshGPU& mesh, uint32_t instanceCount) {
    auto* cmdList = commandList.GetHandle();

    const D3D12_VERTEX_BUFFER_VIEW vertexBufferView = mesh.VertexBuffer.GetVBV(mesh.VertexStride);
    const D3D12_INDEX_BUFFER_VIEW indexBufferView = mesh.IndexBuffer.GetIBV();
    cmdList->IASetVertexBuffers(0, 1, &vertexBufferView);
    cmdList->IASetIndexBuffer(&indexBufferView);
    cmdList->IASetPrimitiveTopology(mesh.PrimitiveTopology);
    cmdList->DrawIndexedInstanced(mesh.IndexCount, instanceCount, 0, 0, 0);
}

} // namespace GEngine
