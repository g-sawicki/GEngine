#include "PCH.hpp"

#include "GPUProfiler.hpp"

#include "Graphics/D3D12/CommandQueue.hpp"

#include <utility>

namespace GEngine {

namespace {

constexpr uint32_t kMaxScopesPerFrame = 512;
constexpr uint32_t kTimestampsPerScope = 2;
constexpr uint32_t kFrameScopeIndex = 0;

} // namespace

GPUProfiler::Scope::Scope(GPUProfiler& profiler, CommandList& commandList, const std::string_view name)
    : m_Profiler(profiler), m_CommandList(commandList), m_Index(profiler.BeginScope(commandList, name)) {}

GPUProfiler::Scope::~Scope() {
    m_Profiler.EndScope(m_CommandList, m_Index);
}

GPUProfiler::GPUProfiler(Device& device, const CommandQueue& commandQueue)
    : m_TimestampQueryHeap(device, kMaxScopesPerFrame * kTimestampsPerScope),
      m_ReadbackBuffer(device, {.Size = kMaxScopesPerFrame * sizeof(ScopeTimestamps) * SwapChain::NumFrames,
                                .HeapType = D3D12_HEAP_TYPE_READBACK}),
      m_ReadbackTimestamps(static_cast<const ScopeTimestamps*>(m_ReadbackBuffer.Map())),
      m_MillisecondsPerTick(1000.0 / static_cast<double>(commandQueue.GetTimestampFrequency())) {}

void GPUProfiler::BeginFrame(CommandList& commandList, const uint32_t frameResourceIndex) {
    m_FrameResourceIndex = frameResourceIndex;
    ReadTimings();
    m_FrameTimings[m_FrameResourceIndex].clear();

    BeginScope(commandList, "Frame");
}

void GPUProfiler::EndFrame(CommandList& commandList) {
    EndScope(commandList, kFrameScopeIndex);
    assert(m_Depth == 0);

    const auto timestampCount =
        static_cast<uint32_t>(m_FrameTimings[m_FrameResourceIndex].size()) * kTimestampsPerScope;
    const uint64_t frameOffset = uint64_t{m_FrameResourceIndex} * kMaxScopesPerFrame * sizeof(ScopeTimestamps);
    m_TimestampQueryHeap.ResolveTimestamps(commandList, timestampCount, m_ReadbackBuffer, frameOffset);
}

uint32_t GPUProfiler::BeginScope(CommandList& commandList, const std::string_view name) {
    std::vector<GPUTiming>& timings = m_FrameTimings[m_FrameResourceIndex];
    const auto scopeIndex = static_cast<uint32_t>(timings.size());
    if (scopeIndex >= kMaxScopesPerFrame)
        throw std::out_of_range("GPUProfiler scopes exhausted.");

    timings.push_back({.Name = name, .Depth = m_Depth++});
    m_TimestampQueryHeap.WriteTimestamp(commandList, scopeIndex * kTimestampsPerScope);
    return scopeIndex;
}

void GPUProfiler::EndScope(CommandList& commandList, const uint32_t scopeIndex) {
    --m_Depth;
    m_TimestampQueryHeap.WriteTimestamp(commandList, scopeIndex * kTimestampsPerScope + 1);
}

void GPUProfiler::ReadTimings() {
    std::vector<GPUTiming>& timings = m_FrameTimings[m_FrameResourceIndex];
    const ScopeTimestamps* const timestamps = m_ReadbackTimestamps + size_t{m_FrameResourceIndex} * kMaxScopesPerFrame;

    for (size_t i{}; i < timings.size(); ++i) {
        const auto [begin, end] = timestamps[i];
        timings[i].Milliseconds = static_cast<double>(end - begin) * m_MillisecondsPerTick;
    }

    std::swap(m_Timings, timings);
}

} // namespace GEngine
