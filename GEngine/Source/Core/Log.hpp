#pragma once

#include <format>
#include <string_view>

namespace GEngine {

enum class LogLevel { Debug, Info, Warning, Error, Critical };
enum class LogSource { Core, Client };

class Log {
  public:
    static void Init();

    template <typename... Args>
    static void Write(LogSource source, LogLevel level, std::format_string<Args...> format, Args&&... args) {
        WriteFormatted(source, level, format.get(), std::make_format_args(args...));
    }

  private:
    static void WriteFormatted(LogSource source, LogLevel level, std::string_view format, std::format_args args);
};

} // namespace GEngine

#define GE_CORE_LOG(logLevel, ...) ::GEngine::Log::Write(::GEngine::LogSource::Core, logLevel, __VA_ARGS__)
#define GE_CORE_DEBUG(...) GE_CORE_LOG(::GEngine::LogLevel::Debug, __VA_ARGS__)
#define GE_CORE_INFO(...) GE_CORE_LOG(::GEngine::LogLevel::Info, __VA_ARGS__)
#define GE_CORE_WARN(...) GE_CORE_LOG(::GEngine::LogLevel::Warning, __VA_ARGS__)
#define GE_CORE_ERROR(...) GE_CORE_LOG(::GEngine::LogLevel::Error, __VA_ARGS__)
#define GE_CORE_CRITICAL(...) GE_CORE_LOG(::GEngine::LogLevel::Critical, __VA_ARGS__)

#define GE_LOG(logLevel, ...) ::GEngine::Log::Write(::GEngine::LogSource::Client, logLevel, __VA_ARGS__)
#define GE_DEBUG(...) GE_LOG(::GEngine::LogLevel::Debug, __VA_ARGS__)
#define GE_INFO(...) GE_LOG(::GEngine::LogLevel::Info, __VA_ARGS__)
#define GE_WARN(...) GE_LOG(::GEngine::LogLevel::Warning, __VA_ARGS__)
#define GE_ERROR(...) GE_LOG(::GEngine::LogLevel::Error, __VA_ARGS__)
#define GE_CRITICAL(...) GE_LOG(::GEngine::LogLevel::Critical, __VA_ARGS__)
