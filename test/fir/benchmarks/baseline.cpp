#include <cmath>
#include <iostream>

#include <simd/Vector.hpp>
#include <simd/functions.hpp>

#include "benchmarks.hpp"

using rack::simd::float_4;
using std::cout;

float decimate(double &internal, float_4 in);

int main(int argc, char *argv[]) {
    // clang-format off
    double notes[16] = {441.7, 491.8, 556.2, 584.9, 661.5, 737.4, 833.1, 877.6, 657.8, 589.1, 742.3, 495.2, 552.7, 827.9, 442.8, 663.1};
    double φ[16]     = {  0,   0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0    };
    double vco[16]   = {  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0  };
    // clang-format on

    double internal = 0.0;
    double checksum = 0.0;
    const double δt = 1.0 / FS4;

    for (size_t sample = 0; sample < SAMPLES; sample++) {
        for (size_t ch = 0; ch < 16; ch++) {
            const double δφ = notes[ch] * δt;

            float_4 φʼ(φ[ch],
                       φ[ch] + δφ,
                       φ[ch] + 2 * δφ,
                       φ[ch] + 3 * δφ);

            φ[ch] += 4.0 * δφ;
            φ[ch] -= std::floor(φ[ch]);

            const float_4 α = rack::simd::sin(float_4(static_cast<float>(2.0 * M_PI)) * φʼ);

            vco[ch] = 5.0f * decimate(internal, α);
            checksum += std::abs(vco[ch]);
        }
    }

    for (size_t ch = 0; ch < 16; ch++) {
        cout << ">> BASELINE: " << ch + 1 << "  " << vco[ch] << "\n";
    }

    cout << ">> CHECKSUM: " << checksum << "   " << internal << "\n";

    return 0;
}

float decimate(double &internal, float_4 in) {
    internal += in[0];
    internal += in[1];
    internal += in[2];
    internal += in[3];

    return in[3];
}