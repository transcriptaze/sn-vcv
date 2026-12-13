#include <cmath>
#include <iostream>

#include <simd/Vector.hpp>
#include <simd/functions.hpp>

#include "benchmarks.hpp"

using rack::simd::float_4;
using std::cout;

constexpr struct {
    const float taps[4][25];
} POLYPHASE_48kHz_18kHz_4x{
    // clang-format off
    .taps = {
        {
             6.89864311e-20,  4.13117697e-05, -1.22883260e-04, -5.15349622e-05,
             8.87755513e-04, -2.20833297e-03,  2.50699338e-03,  6.51754538e-04,
            -8.34628403e-03,  1.72718029e-02, -1.82891357e-02, -5.39563327e-03,
             1.63434319e-01,  1.25412712e-01, -2.89654625e-02, -2.47195449e-03,
             1.19042002e-02, -9.53878332e-03,  3.71926358e-03,  3.37376288e-04,
            -1.46779972e-03,  9.53170918e-04, -2.66820821e-04, -1.39345894e-05,
             1.74895424e-05,
        },
        {
            -6.91684816e-07,  5.92129198e-05, -2.45242886e-04,  3.05886868e-04,
             3.96767899e-04, -2.27554774e-03,  4.32641239e-03, -3.54713571e-03,
            -3.52812517e-03,  1.72811932e-02, -3.17791192e-02,  3.22466648e-02,
             1.84730269e-01,  7.86010809e-02, -3.69930814e-02,  1.04581565e-02,
             3.97067273e-03, -7.49556062e-03,  4.93381805e-03, -1.40778941e-03,
            -4.69067303e-04,  6.98582755e-04, -3.17094208e-04,  4.73095356e-05,
             2.83724693e-06,
        },
        {
             2.83724693e-06,  4.73095356e-05, -3.17094208e-04,  6.98582755e-04,
            -4.69067303e-04, -1.40778941e-03,  4.93381805e-03, -7.49556062e-03,
             3.97067273e-03,  1.04581565e-02, -3.69930814e-02,  7.86010809e-02,
             1.84730269e-01,  3.22466648e-02, -3.17791192e-02,  1.72811932e-02,
            -3.52812517e-03, -3.54713571e-03,  4.32641239e-03, -2.27554774e-03,
             3.96767899e-04,  3.05886868e-04, -2.45242886e-04,  5.92129198e-05,
            -6.91684816e-07,
        },
        {
             1.74895424e-05, -1.39345894e-05, -2.66820821e-04,  9.53170918e-04,
            -1.46779972e-03,  3.37376288e-04,  3.71926358e-03, -9.53878332e-03,
             1.19042002e-02, -2.47195449e-03, -2.89654625e-02,  1.25412712e-01,
             1.63434319e-01, -5.39563327e-03, -1.82891357e-02,  1.72718029e-02,
            -8.34628403e-03,  6.51754538e-04,  2.50699338e-03, -2.20833297e-03,
             8.87755513e-04, -5.15349622e-05, -1.22883260e-04,  4.13117697e-05,
             6.89864311e-20,
        },
    },
    // clang-format on
};

struct FIR4 {
    float_4 K[25] = {};
    float_4 history[50] = {};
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
        const auto &t = POLYPHASE_48kHz_18kHz_4x.taps;
        for (int j = 0; j < 25; j++) {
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
        cout << ">> FIR4f-SIMD: " << ch + 1 << "  " << vco[ch] << "\n";
    }

    cout << ">> CHECKSUM: " << checksum << "   " << "\n";

    return 0;
}

float decimate(struct FIR4 &fir, float_4 in) {
    fir.head = (fir.head == 0) ? 24 : fir.head - 1;

    fir.history[fir.head] = in;
    fir.history[fir.head + 25] = in;

    const float_4 *x = &fir.history[fir.head];

    float_4 a = 0.f;
    float_4 b = 0.f;
    float_4 c = 0.f;
    float_4 d = 0.f;

    for (int i = 0; i < 24; i += 4) {
        a += fir.K[i] * x[i];
        b += fir.K[i + 1] * x[i + 1];
        c += fir.K[i + 2] * x[i + 2];
        d += fir.K[i + 3] * x[i + 3];
    }

    a += fir.K[24] * x[24];
    a += b;
    a += c + d;

    return a[0] + a[1] + a[2] + a[3];
}
