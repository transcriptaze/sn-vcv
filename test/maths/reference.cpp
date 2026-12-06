#include <cmath>

#include "validate.hpp"

namespace reference {
    const double PI2 = M_PI / 2; // π/2

    sn::sn(double ε, double θ, double A, double δx, double δy, double Φ, double m) {
        this->ε = ε;
        this->θ = θ;
        this->A = A;
        this->δx = δx;
        this->δy = δy;
        this->Φ = Φ;
        this->m = m;
    }

    double phi(double a, double b, double θ, double Φ) {

        double dθ = Φ - θ;
        double φ = std::atan(-(a / b) * std::tan(Φ - θ));

        if (dθ < -PI2) {
            φ += M_PI;
        } else if (dθ > PI2) {
            φ -= M_PI;
        }

        return φ;
    }

    void sn::recompute() {
        double εʼ = std::sqrt(1.0f - ε * ε);
        double a = (ε < 0.0f) ? εʼ : 1.0f;
        double b = (ε > 0.0f) ? εʼ : 1.0f;

        double cosθ = std::cos(θ);
        double sinθ = std::sin(θ);

        double u = std::atan(-b * std::tan(θ) / a);
        double v = std::atan((b / std::tan(θ)) * a);
        double tx = a * std::cos(u) * cosθ - b * std::sin(u) * sinθ;
        double ty = b * std::sin(v) * cosθ + a * std::cos(v) * sinθ;
        double δxʼ = tx * δx;
        double δyʼ = ty * δy;

        ζ.pʼ = A * a * cosθ;
        ζ.qʼ = A * b * sinθ;
        ζ.rʼ = A * δxʼ;
        ζ.sʼ = A * a * sinθ;
        ζ.tʼ = A * b * cosθ;
        ζ.uʼ = A * δyʼ;
        ζ.φ = phi(a, b, θ, Φ);
    }

    double sn::υ(double α) {
        double αʼ = m * α - ζ.φ;

        double x = std::cos(αʼ);
        double y = std::sin(αʼ);
        double xʼ = ζ.pʼ * x - ζ.qʼ * y + ζ.rʼ;
        double yʼ = ζ.sʼ * x + ζ.tʼ * y + ζ.uʼ;
        double r = std::hypot(xʼ, yʼ);

        return r > 0.0f ? yʼ / r : 0.0f;
    }

} // namespace reference
