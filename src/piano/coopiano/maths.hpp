#pragma once

namespace maths {

    // clang-format off
    inline int    clamp(int    v, int    min, int    max) { return v < min ? min : (v < max ? v : max); }
    inline float  clamp(float  v, float  min, float  max) { return v < min ? min : (v < max ? v : max); }
    inline double clamp(double v, double min, double max) { return v < min ? min : (v < max ? v : max); }
    // clang-format on

    constexpr unsigned gcd(unsigned a, unsigned b) noexcept { return b == 0 ? a : gcd(b, a % b); }

}; // namespace maths
