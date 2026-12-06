#include <cmath>

#include "validate.hpp"

// Single precision implementation of snʼ.
namespace float32 {
    sn::sn(float ε, float θ, float A, float δx, float δy, float Φ, float m) {
        this->ε = ε;
        this->θ = θ;
        this->A = A;
        this->δx = δx;
        this->δy = δy;
        this->Φ = Φ;
        this->m = m;
    }

    // float sn::υ(float α) {
    //     float αʼ = m * α - ζ.φ;
    //
    //     float x = std::cos(αʼ);
    //     float y = std::sin(αʼ);
    //     float xʼ = ζ.pʼ * x - ζ.qʼ * y + ζ.rʼ;
    //     float yʼ = ζ.sʼ * x + ζ.tʼ * y + ζ.uʼ;
    //     float r = std::hypot(xʼ, yʼ);
    //
    //     return r > 0.0f ? yʼ / r : 0.0f;
    // }

    // void sn::recompute() {
    //     const double εʼ = std::sqrt(1.0f - ε * ε);
    //     const double a = (ε < 0.0f) ? εʼ : 1.0f;
    //     const double b = (ε > 0.0f) ? εʼ : 1.0f;
    //
    //     const double cosθ = std::cos(θ);
    //     const double sinθ = std::sin(θ);
    //     const double tanθ = std::tan(θ);
    //
    //     const double u = std::atan2(-b * tanθ, a);
    //     const double v = std::atan2(a * b, tanθ);
    //
    //     const double tx = a * std::cos(u) * cosθ - b * std::sin(u) * sinθ;
    //     const double ty = b * std::sin(v) * cosθ + a * std::cos(v) * sinθ;
    //     const double δxʼ = tx * δx;
    //     const double δyʼ = ty * δy;
    //     const double δθ = Φ - θ;
    //
    //     ζ.pʼ = A * a * cosθ;
    //     ζ.qʼ = A * b * sinθ;
    //     ζ.rʼ = A * δxʼ;
    //     ζ.sʼ = A * a * sinθ;
    //     ζ.tʼ = A * b * cosθ;
    //     ζ.uʼ = A * δyʼ;
    //     ζ.φ = std::atan2(-std::sin(δθ) * a, std::cos(δθ) * b);
    // }

    float sn::υ(float α) {
        float αʼ = m * α - ζ.φ;

        float x = std::cos(αʼ);
        float y = std::sin(αʼ);
        float xʼ = ζ.pʼ * x - ζ.qʼ * y + ζ.rʼ;
        float yʼ = ζ.sʼ * x + ζ.tʼ * y + ζ.uʼ;
        float r = std::hypot(xʼ, yʼ);

        return r > 0.0f ? yʼ / r : 0.0f;
    }

    void sn::recompute() {
        const float εʼ = std::sqrt(1.0f - ε * ε);
        const float a = (ε < 0.0f) ? εʼ : 1.0f;
        const float b = (ε > 0.0f) ? εʼ : 1.0f;

        const float cosθ = std::cos(θ);
        const float sinθ = std::sin(θ);
        const float tanθ = std::tan(θ);

        const float u = std::atan2(-b * tanθ, a);
        const float v = std::atan2(a * b, tanθ);

        const float tx = a * std::cos(u) * cosθ - b * std::sin(u) * sinθ;
        const float ty = b * std::sin(v) * cosθ + a * std::cos(v) * sinθ;
        const float δxʼ = tx * δx;
        const float δyʼ = ty * δy;
        const float δθ = Φ - θ;

        ζ.pʼ = A * a * cosθ;
        ζ.qʼ = A * b * sinθ;
        ζ.rʼ = A * δxʼ;
        ζ.sʼ = A * a * sinθ;
        ζ.tʼ = A * b * cosθ;
        ζ.uʼ = A * δyʼ;
        ζ.φ = std::atan2(-std::sin(δθ) * a, std::cos(δθ) * b);
    }

} // namespace float32
