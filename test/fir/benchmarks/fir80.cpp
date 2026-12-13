#include <cmath>
#include <iostream>

#include <simd/Vector.hpp>
#include <simd/functions.hpp>

#include "benchmarks.hpp"

using rack::simd::float_4;
using std::cout;

constexpr struct {
    const double taps[4][20];
} POLYPHASE_48kHz_16kHz_4x{
    // clang-format off
    .taps = {
        {
            -1.08024803e-19, -2.18966803e-05, -2.95463461e-04,  1.16753489e-03,
            -7.25313163e-04, -4.03999084e-03,  1.03826102e-02, -5.04766285e-03,
            -2.59043185e-02,  8.50959014e-02,  1.64664957e-01,  4.74514698e-02,
            -2.99288535e-02,  4.35099845e-03,  6.52415276e-03, -4.66093541e-03,
             5.96331644e-04,  6.72983375e-04, -2.91687683e-04,  1.18002290e-05,
        },
        {
             4.55698234e-06, -9.79952620e-05, -1.45367948e-04,  1.46346623e-03,
            -2.39130920e-03, -1.74214123e-03,  1.20670657e-02, -1.60260587e-02,
            -1.13511897e-02,  1.21007953e-01,  1.49181559e-01,  1.38439389e-02,
            -2.55266201e-02,  1.02507227e-02,  2.04349123e-03, -3.91431221e-03,
             1.32773236e-03,  1.90991103e-04, -2.02892852e-04,  1.37926875e-05,
        },
        {
             1.37926875e-05, -2.02892852e-04,  1.90991103e-04,  1.32773236e-03,
            -3.91431221e-03,  2.04349123e-03,  1.02507227e-02, -2.55266201e-02,
             1.38439389e-02,  1.49181559e-01,  1.21007953e-01, -1.13511897e-02,
            -1.60260587e-02,  1.20670657e-02, -1.74214123e-03, -2.39130920e-03,
             1.46346623e-03, -1.45367948e-04, -9.79952620e-05,  4.55698234e-06,
        },
        {
             1.18002290e-05, -2.91687683e-04,  6.72983375e-04,  5.96331644e-04,
            -4.66093541e-03,  6.52415276e-03,  4.35099845e-03, -2.99288535e-02,
             4.74514698e-02,  1.64664957e-01,  8.50959014e-02, -2.59043185e-02,
            -5.04766285e-03,  1.03826102e-02, -4.03999084e-03, -7.25313163e-04,
             1.16753489e-03, -2.95463461e-04, -2.18966803e-05, -1.08024803e-19,
        },
    },
    // clang-format on
};

struct FIR4 {
    float_4 K[20] = {};
    float_4 history[40] = {};
    int head = 0;
};

float decimate(struct FIR4 &filter, float_4 in);

int main(int argc, char *argv[]) {
    // clang-format off
    double notes[16] = {441.7, 491.8, 556.2, 584.9, 661.5, 737.4, 833.1, 877.6, 657.8, 589.1, 742.3, 495.2, 552.7, 827.9, 442.8, 663.1};
    double φ[16]     = {  0,   0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0    };
    double vco[16]   = {  0.0, 0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0  };
    // clang-format on

    double checksum = 0.0;
    const double δt = 1.0 / FS4;

    FIR4 filter[16];

    for (int i = 0; i < 16; i++) {
        const auto &t = POLYPHASE_48kHz_16kHz_4x.taps;
        for (int j = 0; j < 20; j++) {
            filter[i].K[j] = float_4(t[3][j], t[2][j], t[1][j], t[0][j]);
        }
    }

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

            vco[ch] = 5.0f * decimate(filter[ch], α);
            checksum += std::abs(vco[ch]);
        }
    }

    for (size_t ch = 0; ch < 16; ch++) {
        cout << ">> FIR80: " << ch + 1 << "  " << vco[ch] << "\n";
    }

    cout << ">> CHECKSUM: " << checksum << "   " << "\n";

    return 0;
}

float decimate(struct FIR4 &fir, float_4 in) {
    fir.head = (fir.head == 0) ? 19 : fir.head - 1;

    fir.history[fir.head] = in;
    fir.history[fir.head + 20] = in;

    const float_4 *x = &fir.history[fir.head];

    float_4 a = 0.f;
    float_4 b = 0.f;
    float_4 c = 0.f;
    float_4 d = 0.f;

    for (int i = 0; i < 19; i += 4) {
        a += fir.K[i] * x[i];
        b += fir.K[i + 1] * x[i + 1];
        c += fir.K[i + 2] * x[i + 2];
        d += fir.K[i + 3] * x[i + 3];
    }

    a += fir.K[19] * x[19];
    a += b;
    a += c + d;

    return a[0] + a[1] + a[2] + a[3];
}
