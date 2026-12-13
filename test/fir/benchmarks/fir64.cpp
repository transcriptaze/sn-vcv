#include <cmath>
#include <iostream>

#include <simd/Vector.hpp>
#include <simd/functions.hpp>

#include "benchmarks.hpp"

using rack::simd::float_4;
using std::cout;

constexpr struct {
    const float taps[4][16];
} POLYPHASE64_48kHz_14kHz_4x{
    // clang-format off
    .taps = {
        {
            -1.34203011e-19,  5.72680033e-06, -9.08745084e-04,  1.37501865e-03,
             5.28465863e-03, -1.34621597e-02, -9.76409981e-03,  8.64583406e-02,
             1.44419767e-01,  5.74175230e-02, -1.89671841e-02, -6.93191319e-03,
             5.60361235e-03,  7.37678562e-05, -6.43671570e-04,  4.37674737e-05,
        },
        {
             9.25131106e-06, -1.20432395e-04, -9.89226112e-04,  3.02547981e-03,
             3.12914484e-03, -1.90073977e-02,  6.70290953e-03,  1.13056376e-01,
             1.33397554e-01,  2.97724795e-02, -2.15252938e-02, -1.06125984e-03,
             4.63031350e-03, -7.07732762e-04, -3.48429618e-04,  3.18553659e-05,
        },
        {
             3.18553659e-05, -3.48429618e-04, -7.07732762e-04,  4.63031350e-03,
            -1.06125984e-03, -2.15252938e-02,  2.97724795e-02,  1.33397554e-01,
             1.13056376e-01,  6.70290953e-03, -1.90073977e-02,  3.12914484e-03,
             3.02547981e-03, -9.89226112e-04, -1.20432395e-04,  9.25131106e-06,
        },
        {
             4.37674737e-05, -6.43671570e-04,  7.37678562e-05,  5.60361235e-03,
            -6.93191319e-03, -1.89671841e-02,  5.74175230e-02,  1.44419767e-01,
             8.64583406e-02, -9.76409981e-03, -1.34621597e-02,  5.28465863e-03,
             1.37501865e-03, -9.08745084e-04,  5.72680033e-06, -1.34203011e-19,
        },
    },
    // clang-format on
};

struct FIR4 {
    float_4 K[16] = {};
    float_4 history[32] = {};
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
        const auto &t = POLYPHASE64_48kHz_14kHz_4x.taps;
        for (int j = 0; j < 16; j++) {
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
        cout << ">> FIR64: " << ch + 1 << "  " << vco[ch] << "\n";
    }

    cout << ">> CHECKSUM: " << checksum << "   " << "\n";

    return 0;
}

float decimate(struct FIR4 &fir, float_4 in) {
    fir.head = (fir.head == 0) ? 15 : fir.head - 1;

    fir.history[fir.head] = in;
    fir.history[fir.head + 16] = in;

    const float_4 *x = &fir.history[fir.head];

    float_4 a = 0.f;
    float_4 b = 0.f;
    float_4 c = 0.f;
    float_4 d = 0.f;

    for (int i = 0; i < 15; i += 4) {
        a += fir.K[i] * x[i];
        b += fir.K[i + 1] * x[i + 1];
        c += fir.K[i + 2] * x[i + 2];
        d += fir.K[i + 3] * x[i + 3];
    }

    a += fir.K[15] * x[15];
    a += b;
    a += c + d;

    return a[0] + a[1] + a[2] + a[3];
}
