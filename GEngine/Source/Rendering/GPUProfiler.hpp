#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/QueryHeap.hpp"
#include "Graphics/D3D12/SwapChain.hpp"

#include <array>
#include <span>
#include <string_view>
#include <vector>

namespace GEngine {

class CommandList;
class CommandQueue;
class Device;

struct GPUTiming {
    std::string_view Name;
    uint32_t Depth{};
    double Milliseconds{};
};

class GPUProfiler {
  public:
    class Scope {
      public:
        Scope(GPUProfiler& profiler, CommandList& commandList, std::string_view name);
        ~Scope();

        GE_NO_COPY_NO_MOVE(Scope)

      private:
        GPUProfiler& m_Profiler;
        CommandList& m_CommandList;
        uint32_t m_Index;
    };

    GPUProfiler(Device& device, const CommandQueue& commandQueue);

    GE_NO_COPY_NO_MOVE(GPUProfiler)

    void BeginFrame(CommandList& commandList, uint32_t frameResourceIndex);
    void EndFrame(CommandList& commandList);

    [[nodiscard]] std::span<const GPUTiming> GetTimings() const noexcept { return m_Timings; }

  private:
    struct ScopeTimestamps {
        uint64_t Begin;
        uint64_t End;
    };

    uint32_t BeginScope(CommandList& commandList, std::string_view name);
    void EndScope(CommandList& commandList, uint32_t scopeIndex);
    void ReadTimings();

    QueryHeap m_TimestampQueryHeap;
    Buffer m_ReadbackBuffer;
    const ScopeTimestamps* m_ReadbackTimestamps;
    double m_MillisecondsPerTick;

    std::array<std::vector<GPUTiming>, SwapChain::NumFrames> m_FrameTimings;
    uint32_t m_FrameResourceIndex{};
    uint32_t m_Depth{};

    std::vector<GPUTiming> m_Timings;
};

} // namespace GEngine
