#pragma once

#include <cstdint>

namespace GEngine {

class CommandList;
struct GpuMesh;

void DrawMesh(CommandList& commandList, const GpuMesh& mesh, uint32_t instanceCount = 1);

} // namespace GEngine
