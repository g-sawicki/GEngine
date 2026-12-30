#pragma once

#include "Core/Log.hpp"

#include <chrono>
#include <string>
#include <utility>

namespace GEngine {

class Timer {
  public:
    Timer() { Reset(); }

    void Reset() { m_Start = std::chrono::high_resolution_clock::now(); }

    template <typename Period = std::ratio<1>>
    float Elapsed() {
        return std::chrono::duration<float, Period>(std::chrono::high_resolution_clock::now() - m_Start).count();
    }

  private:
    std::chrono::time_point<std::chrono::high_resolution_clock> m_Start{};
};

class ScopedTimer {
  public:
    ScopedTimer(std::string message, LogLevel level = LogLevel::Debug) : m_Message(std::move(message)), m_Level(level) {
        m_Timer.Reset();
    }

    ~ScopedTimer() {
        const float elapsedMs = m_Timer.Elapsed<std::milli>();
        GE_CORE_LOG(m_Level, "{} in {:.2f} ms", m_Message, elapsedMs);
    }

  private:
    Timer m_Timer{};
    std::string m_Message{};
    LogLevel m_Level{LogLevel::Debug};
};

#define GE_CONCAT_IMPL(a, b) a##b
#define GE_CONCAT(a, b) GE_CONCAT_IMPL(a, b)
#define GE_SCOPED_TIMER(...) ::GEngine::ScopedTimer GE_CONCAT(ge_scoped_timer_, __COUNTER__)(__VA_ARGS__)

} // namespace GEngine
