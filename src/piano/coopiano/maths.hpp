#pragma once

namespace maths {

    inline int clamp(int v, int min, int max) { return v < min ? min : (v < max ? v : max); }

    inline double clamp(double v, double min, double max) { return v < min ? min : (v < max ? v : max); }

    inline float clamp(float v, float min, float max) { return v < min ? min : (v < max ? v : max); }
}; // namespace maths
