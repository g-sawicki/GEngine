#pragma once

#include <cstdint>

namespace GEngine {

class CommandList;
struct MeshGPU;

void DrawMesh(CommandList& commandList, const MeshGPU& mesh, uint32_t instanceCount = 1);

} // namespace GEngine
