#pragma once

#include <bit>
#include <cassert>
#include <concepts>

namespace GEngine {

template <typename T>
constexpr bool is_powerof2(T v) {
    return v && ((v & (v - 1)) == 0);
}

template <auto Multiple, std::unsigned_integral T>
    requires(is_powerof2(Multiple))
constexpr T RoundUp(T number) {
    return (number + static_cast<T>(Multiple) - 1) & ~static_cast<T>(Multiple - 1);
}

template <typename T>
constexpr T DivideRoundUp(T numerator, T denominator) {
    return (numerator + denominator - 1) / denominator;
}

template <std::unsigned_integral T>
constexpr T RoundUp(T number, T multiple) {
    assert(multiple != 0);
    return DivideRoundUp(number, multiple) * multiple;
}

constexpr float Halton(uint32_t index, const uint32_t base) {
    float f = 1.0f;
    float r = 0.0f;
    while (index > 0) {
        f /= static_cast<float>(base);
        r += f * static_cast<float>(index % base);
        index /= base;
    }
    return r;
}

} // namespace GEngine
