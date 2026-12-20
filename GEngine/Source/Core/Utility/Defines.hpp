#pragma once

namespace GEngine {

#if defined(NDEBUG)
inline constexpr bool IS_DEBUG_BUILD{false};
#else
inline constexpr bool IS_DEBUG_BUILD{true};
#endif

} // namespace GEngine

#define GE_DEFAULT_MOVE(ClassName)                                                                                     \
    ClassName(ClassName&&) noexcept = default;                                                                         \
    ClassName& operator=(ClassName&&) noexcept = default;

#define GE_NO_COPY(ClassName)                                                                                          \
    ClassName(const ClassName&) = delete;                                                                              \
    ClassName& operator=(const ClassName&) = delete;

#define GE_NO_MOVE(ClassName)                                                                                          \
    ClassName(ClassName&&) = delete;                                                                                   \
    ClassName& operator=(ClassName&&) = delete;

#define GE_NO_COPY_DEFAULT_MOVE(ClassName)                                                                             \
    GE_NO_COPY(ClassName)                                                                                              \
    GE_DEFAULT_MOVE(ClassName)

#define GE_NO_COPY_NO_MOVE(ClassName)                                                                                  \
    GE_NO_COPY(ClassName)                                                                                              \
    GE_NO_MOVE(ClassName)
