#include "sn.hpp"
#include "maths/maths.hpp"

using rack::simd::float_4;
using rack::simd::int32_4;

// Control rates
const std::vector<unsigned> KRATE = {1, 64, 128, 256};                   // k-rates
const std::vector<std::string> KRATES = {"1", "¹⁄₆₄", "¹⁄₁₂₈", "¹⁄₂₅₆"}; // k-rate labels

// AUX port
const float AUX_FREQUENCY = 25.0;                                     // AUX output fixed frequency (Hz)
const std::vector<float> AUX_GAIN = {1.f, 0.5f, 0.333f, 0.25f, 0.2f}; // AUX output gain values
const std::vector<std::string> AUX_MODES = {"OSC", "SUM", "POLY"};    // AUX mode labels
const std::vector<std::string> AUX_GAINS = {"1", "½", "⅓", "¼", "⅕"}; // AUX gain labels

// anti-aliasing menu options
const std::vector<std::string> ANTIALIASING = {
    "None",
    "12.5kHz LPF",
    "2x 16kHz LPF",
    "2x oversampling, 16kHz LPF",
    "2x oversampling, 2x 16kHz LPF",
    "4x oversampling, 16kHz LPF",
    "4x oversampling, 2x 16kHz LPF",
};

// DC blocking menu options
const std::vector<std::string> DCBLOCKING = {
    "Off",
    "Slow",
    "Medium",
    "Fast",
};

// aliasing widget update rates
const std::vector<std::string> ALIASING = {
    "Off",
    "100ms",
    "200ms",
    "500ms",
};

// SN
void SN::recompute() {
    const double εʼ = std::sqrt(1.0f - ε * ε);
    const double a = (ε < 0.0f) ? εʼ : 1.0f;
    const double b = (ε > 0.0f) ? εʼ : 1.0f;

    const double cosθ = std::cos(θ);
    const double sinθ = std::sin(θ);
    const double tanθ = std::tan(θ);

    const double u = std::atan2(-b * tanθ, a);
    const double v = std::atan2(a * b, tanθ);

    const double tx = a * std::cos(u) * cosθ - b * std::sin(u) * sinθ;
    const double ty = b * std::sin(v) * cosθ + a * std::cos(v) * sinθ;
    const double δxʼ = tx * δx;
    const double δyʼ = ty * δy;
    const double δθ = Φ - θ;

    ζ.pʼ = A * a * cosθ;
    ζ.qʼ = A * b * sinθ;
    ζ.rʼ = A * δxʼ;
    ζ.sʼ = A * a * sinθ;
    ζ.tʼ = A * b * cosθ;
    ζ.uʼ = A * δyʼ;
    ζ.φ = std::atan2(-std::sin(δθ) * a, std::cos(δθ) * b);

    const double φʼ = ζ.φ / (2.0 * M_PI);

    ζ.φʼ = static_cast<uint32_t>(static_cast<int64_t>(φʼ * 4294967296.0));

    P = float_4(ζ.pʼ);
    Q = float_4(ζ.qʼ);
    R = float_4(ζ.rʼ);
    S = float_4(ζ.sʼ);
    T = float_4(ζ.tʼ);
    U = float_4(ζ.uʼ);
}

float SN::υ(float α) {
    float αʼ = m * α - ζ.φ;

    float x = std::cos(αʼ);
    float y = std::sin(αʼ);
    float xʼ = ζ.pʼ * x - ζ.qʼ * y + ζ.rʼ;
    float yʼ = ζ.sʼ * x + ζ.tʼ * y + ζ.uʼ;
    float r = std::hypot(xʼ, yʼ);

    return r > 0.0f ? yʼ / r : 0.0f;
}

float_4 SN::υ4(float α, float δα) {
    const float_4 lanes(0.f, 1.f, 2.f, 3.f);
    const float δαʼ = δα / 4;
    const float_4 α0 = (m * α - ζ.φ) + lanes * δαʼ;

    const float_4 x = rack::simd::cos(α0);
    const float_4 y = rack::simd::sin(α0);

    const float_4 xʼ = P * x - Q * y + R;
    const float_4 yʼ = S * x + T * y + U;
    const float_4 r = xʼ * xʼ + yʼ * yʼ + 1e-30f;

    return yʼ / rack::simd::sqrt(r);
}

float SN::υ_sincos(uint32_t φ) {
    const uint32_t α = uint32_t(int32_t(std::lround(m))) * φ - ζ.φʼ;

    float x;
    float y;
    sincos(α, y, x);

    const float xʼ = ζ.pʼ * x - ζ.qʼ * y + ζ.rʼ;
    const float yʼ = ζ.sʼ * x + ζ.tʼ * y + ζ.uʼ;
    const float r = xʼ * xʼ + yʼ * yʼ + 1e-30f;

    return yʼ / std::sqrt(r);
}

float_4 SN::υ4_sincos(uint32_t φ, uint32_t δφ) {
    const uint32_t α = uint32_t(int32_t(std::lround(m))) * φ - ζ.φʼ;
    const uint32_t δα = uint32_t(int32_t(δφ) >> 2); // signed for -ve δφ

    alignas(16) float xs[4];
    alignas(16) float ys[4];

    sincos(α, ys[0], xs[0]);
    sincos(α + δα, ys[1], xs[1]);
    sincos(α + 2u * δα, ys[2], xs[2]);
    sincos(α + 3u * δα, ys[3], xs[3]);

    const float_4 x = float_4::load(xs);
    const float_4 y = float_4::load(ys);

    const float_4 xʼ = P * x - Q * y + R;
    const float_4 yʼ = S * x + T * y + U;
    const float_4 r = xʼ * xʼ + yʼ * yʼ + 1e-30f;

    return yʼ / rack::simd::sqrt(r);
}

float_4 SN::υ4_sincos4(uint32_t φ, uint32_t δφ) {
    const uint32_t α = uint32_t(int32_t(std::lround(m))) * φ - ζ.φʼ;
    const uint32_t δα = uint32_t(int32_t(δφ) >> 2); // signed for -ve δφ

    const int32_4 αʼ(int32_t(α), int32_t(α + δα), int32_t(α + 2u * δα), int32_t(α + 3u * δα));

    float_4 x, y;
    sincos4(αʼ, y, x);

    const float_4 xʼ = P * x - Q * y + R;
    const float_4 yʼ = S * x + T * y + U;
    const float_4 r = xʼ * xʼ + yʼ * yʼ + 1e-30f;

    return yʼ / rack::simd::sqrt(r);
}
