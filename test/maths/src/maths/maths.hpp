#pragma once

#include <cstdint>

// #include <simd/Vector.hpp>

struct SC {
    float s, c;
};

extern SC table[2048];

constexpr int BITS = 11; // N = 2048
constexpr uint32_t NBITS = 1u << BITS;
constexpr float STEP = float(2.0 * M_PI / NBITS);

inline __attribute__((always_inline)) void sincos(uint32_t phase, float &sin, float &cos) {
    const uint32_t idx = (phase + (1u << (31 - BITS))) >> (32 - BITS);
    const SC e = table[idx];

    // bithack: residual in [-0.5, 0.5), flip the sign bit to make the offset unsigned, drop it into the
    //          mantissa of a float in [1,2) and subtract 1.5
    //
    // Fractionally faster than the equivalent:
    //
    // const float d = float(int32_t(phase << BITS)) * (STEP / 4294967296.0f);
    const uint32_t m = (((phase << BITS) ^ 0x80000000u) >> 9) | 0x3f800000u;
    float f;
    std::memcpy(&f, &m, 4);
    const float d = (f - 1.5f) * STEP;

    sin = e.s + e.c * d;
    cos = e.c - e.s * d;
}

// static inline __attribute__((always_inline)) void sincos4(rack::simd::int32_4 phase, rack::simd::float_4 &s, rack::simd::float_4 &c) {
//     rack::simd::int32_4 idx = (phase + rack::simd::int32_4(1 << (31 - BITS))) >> (32 - BITS);
//
//     alignas(16) float ts[4], tc[4];
//     for (int k = 0; k < 4; k++) {
//         const SC e = table[idx[k]];
//         ts[k] = e.s;
//         tc[k] = e.c;
//     }
//
//     const rack::simd::float_4 s0 = rack::simd::float_4::load(ts);
//     const rack::simd::float_4 c0 = rack::simd::float_4::load(tc);
//
//     const rack::simd::int32_4 m = (((phase << BITS) ^ rack::simd::int32_4(INT32_MIN)) >> 9) | rack::simd::int32_4(0x3f800000);
//     const rack::simd::float_4 d = (rack::simd::float_4::cast(m) - 1.5f) * STEP; // cast = reinterpret the bits
//
//     s = s0 + c0 * d;
//     c = c0 - s0 * d;
// }
