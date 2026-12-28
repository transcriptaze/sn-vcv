#include <string>

#include "../lib/sine.hpp"
#include "sn-debug.hpp"

using rack::simd::float_4;

const int sn_debug::CHANNELS = 1;
const float sn_debug::VELOCITY = 1.0f;

const auto SN_DEBUG_PITCH = mm2px(Vec(7.33, 36.25));
const auto SN_DEBUG_RAMP = mm2px(Vec(7.33, 62.59));
const auto SN_DEBUG_TRIGGER = mm2px(Vec(7.33, 75.29));
const auto SN_DEBUG_REF_VCO = mm2px(Vec(7.33, 94.815));
const auto SN_DEBUG_OUTPUT_VCO = mm2px(Vec(7.33, 114.34));

const std::vector<std::string> MODES = {
    "baseline",
    "baseline (per channel)",
    "baseline (per channel, std::array)",
    "sine",
    "sinef",
    "sine4",
    "sine (fast)",
    "sine (lookup)",
    "sn::υ",
    "sn::υ4",
    "sn::υ4 (double)",
    "sn::υ4d",
    "sn::υ (sincos)",
    "sn::υ4 (sincos)",
    "sn::υ4 (sincos_4)",
    "sn::υ4 (FIR_100)",
    "sn::υ4 (FIR_80)",
    "sn::υ4 (FIR_64)",
    "sn::υ4 (IIR)",
    "lpf (none)",
    "lpf (IIR)",
    "lpf (IIR4)",
    "lpf (FIR100)",
    "lpf (FIR4x)",
    "lpf (FIR2x2)",
};

// baseline
constexpr double TWO_TO_32 = 4294967296.0; // 2^32
constexpr uint32_t MAX_RAMP = 2147483647U;

constexpr struct {
    const double taps[100];
} FIR100_48kHz_4kHz{
    // clang-format off
    .taps = {
            -6.31000809e-20,  6.16661683e-07, -2.52950683e-06, -1.59972262e-05,
            -4.00941008e-05, -6.48480682e-05, -7.09600181e-05, -3.67921344e-05,
             5.01299166e-05,  1.81202073e-04,  3.20047050e-04,  4.06229558e-04,
             3.71750481e-04,  1.67933405e-04, -2.04998593e-04, -6.77202708e-04,
            -1.10922179e-03, -1.32014853e-03, -1.14251696e-03, -4.91410313e-04,
             5.74279994e-04,  1.82434824e-03,  2.88443996e-03,  3.32447375e-03,
             2.79412747e-03,  1.17005395e-03, -1.33432340e-03, -4.14524291e-03,
            -6.42232704e-03, -7.26777734e-03, -6.00932803e-03, -2.48057359e-03,
             2.79428453e-03,  8.59352762e-03,  1.32114462e-02,  1.48739129e-02,
             1.22711588e-02,  5.07115336e-03, -5.74157969e-03, -1.78315891e-02,
            -2.78448567e-02, -3.20750525e-02, -2.73329969e-02, -1.18163875e-02,
             1.42463375e-02,  4.83670764e-02,  8.60813531e-02,  1.21716159e-01,
             1.49489089e-01,  1.64693623e-01,  1.64693623e-01,  1.49489089e-01,
             1.21716159e-01,  8.60813531e-02,  4.83670764e-02,  1.42463375e-02,
            -1.18163875e-02, -2.73329969e-02, -3.20750525e-02, -2.78448567e-02,
            -1.78315891e-02, -5.74157969e-03,  5.07115336e-03,  1.22711588e-02,
             1.48739129e-02,  1.32114462e-02,  8.59352762e-03,  2.79428453e-03,
            -2.48057359e-03, -6.00932803e-03, -7.26777734e-03, -6.42232704e-03,
            -4.14524291e-03, -1.33432340e-03,  1.17005395e-03,  2.79412747e-03,
             3.32447375e-03,  2.88443996e-03,  1.82434824e-03,  5.74279994e-04,
            -4.91410313e-04, -1.14251696e-03, -1.32014853e-03, -1.10922179e-03,
            -6.77202708e-04, -2.04998593e-04,  1.67933405e-04,  3.71750481e-04,
             4.06229558e-04,  3.20047050e-04,  1.81202073e-04,  5.01299166e-05,
            -3.67921344e-05, -7.09600181e-05, -6.48480682e-05, -4.00941008e-05,
            -1.59972262e-05, -2.52950683e-06,  6.16661683e-07, -6.31000809e-20,
    },
    // clang-format on
};

constexpr struct {
    const float taps[100];
} FIR100_48kHz_16kHz{
    // clang-format off
    .taps = {
       -6.31000809e-20,  6.16661683e-07, -2.52950683e-06, -1.59972262e-05,
       -4.00941008e-05, -6.48480682e-05, -7.09600181e-05, -3.67921344e-05,
        5.01299166e-05,  1.81202073e-04,  3.20047050e-04,  4.06229558e-04,
        3.71750481e-04,  1.67933405e-04, -2.04998593e-04, -6.77202708e-04,
       -1.10922179e-03, -1.32014853e-03, -1.14251696e-03, -4.91410313e-04,
        5.74279994e-04,  1.82434824e-03,  2.88443996e-03,  3.32447375e-03,
        2.79412747e-03,  1.17005395e-03, -1.33432340e-03, -4.14524291e-03,
       -6.42232704e-03, -7.26777734e-03, -6.00932803e-03, -2.48057359e-03,
        2.79428453e-03,  8.59352762e-03,  1.32114462e-02,  1.48739129e-02,
        1.22711588e-02,  5.07115336e-03, -5.74157969e-03, -1.78315891e-02,
       -2.78448567e-02, -3.20750525e-02, -2.73329969e-02, -1.18163875e-02,
        1.42463375e-02,  4.83670764e-02,  8.60813531e-02,  1.21716159e-01,
        1.49489089e-01,  1.64693623e-01,  1.64693623e-01,  1.49489089e-01,
        1.21716159e-01,  8.60813531e-02,  4.83670764e-02,  1.42463375e-02,
       -1.18163875e-02, -2.73329969e-02, -3.20750525e-02, -2.78448567e-02,
       -1.78315891e-02, -5.74157969e-03,  5.07115336e-03,  1.22711588e-02,
        1.48739129e-02,  1.32114462e-02,  8.59352762e-03,  2.79428453e-03,
       -2.48057359e-03, -6.00932803e-03, -7.26777734e-03, -6.42232704e-03,
       -4.14524291e-03, -1.33432340e-03,  1.17005395e-03,  2.79412747e-03,
        3.32447375e-03,  2.88443996e-03,  1.82434824e-03,  5.74279994e-04,
       -4.91410313e-04, -1.14251696e-03, -1.32014853e-03, -1.10922179e-03,
       -6.77202708e-04, -2.04998593e-04,  1.67933405e-04,  3.71750481e-04,
        4.06229558e-04,  3.20047050e-04,  1.81202073e-04,  5.01299166e-05,
       -3.67921344e-05, -7.09600181e-05, -6.48480682e-05, -4.00941008e-05,
       -1.59972262e-05, -2.52950683e-06,  6.16661683e-07, -6.31000809e-20,
    },
    // clang-format on
};

constexpr struct {
    const double taps[4][25];
} POLYPHASE_48kHz_4kHz_4x{
    // clang-format off
    .taps = {
        {
            -1.77102913e-20, -1.35731598e-05, -1.48139588e-04, -5.24548369e-04,
            -1.10621008e-03, -1.48828387e-03, -7.84227383e-04,  2.17416700e-03,
             8.25742764e-03,  1.73148837e-02,  2.77692537e-02,  3.69203082e-02,
             4.19570827e-02,  4.12048864e-02,  3.49187648e-02,  2.51607770e-02,
             1.48335280e-02,  6.42856741e-03,  1.16344477e-03, -1.12544271e-03,
            -1.45217320e-03, -9.55548395e-04, -4.05126583e-04, -9.53492038e-05,
            -4.48993933e-06,
        },
        {
             1.58523745e-07, -3.02067613e-05, -2.16755240e-04, -6.58650572e-04,
            -1.24696685e-03, -1.45816534e-03, -3.00782973e-04,  3.38539021e-03,
             1.02796404e-02,  1.98895393e-02,  3.02969902e-02,  3.86588443e-02,
             4.23373963e-02,  4.00973993e-02,  3.26959301e-02,  2.25190143e-02,
             1.24790772e-02,  4.80313664e-03,  3.43011328e-04, -1.34359576e-03,
            -1.36668711e-03, -8.04023715e-04, -3.02305424e-04, -5.67169343e-05,
            -6.50254277e-07,
        },
        {
            -6.50254277e-07, -5.67169343e-05, -3.02305424e-04, -8.04023715e-04,
            -1.36668711e-03, -1.34359576e-03,  3.43011328e-04,  4.80313664e-03,
             1.24790772e-02,  2.25190143e-02,  3.26959301e-02,  4.00973993e-02,
             4.23373963e-02,  3.86588443e-02,  3.02969902e-02,  1.98895393e-02,
             1.02796404e-02,  3.38539021e-03, -3.00782973e-04, -1.45816534e-03,
            -1.24696685e-03, -6.58650572e-04, -2.16755240e-04, -3.02067613e-05,
             1.58523745e-07,
        },
        {
            -4.48993933e-06, -9.53492038e-05, -4.05126583e-04, -9.55548395e-04,
            -1.45217320e-03, -1.12544271e-03,  1.16344477e-03,  6.42856741e-03,
             1.48335280e-02,  2.51607770e-02,  3.49187648e-02,  4.12048864e-02,
             4.19570827e-02,  3.69203082e-02,  2.77692537e-02,  1.73148837e-02,
             8.25742764e-03,  2.17416700e-03, -7.84227383e-04, -1.48828387e-03,
            -1.10621008e-03, -5.24548369e-04, -1.48139588e-04, -1.35731598e-05,
            -1.77102913e-20,
        },
    },
    // clang-format on
};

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

constexpr struct {
    const float taps[19];
} FIR19_48kHz_4kHz{
    // clang-format off
    .taps = {
  4.97607585e-04 , 0.00000000e+00, -4.47609220e-03,  0.00000000e+00,
  2.08614233e-02 , 0.00000000e+00, -7.19429203e-02,  0.00000000e+00,
  3.05060082e-01 , 4.99999799e-01,  3.05060082e-01,  0.00000000e+00,
 -7.19429203e-02 , 0.00000000e+00,  2.08614233e-02,  0.00000000e+00,
 -4.47609220e-03 , 0.00000000e+00,  4.97607585e-04,
    },
    // clang-format on
};

constexpr struct {
    const float taps[43];
} FIR43_48kHz_4kHz{
    // clang-format off
    .taps = {
  1.84483388e-05, 0.00000000e+00, -1.18017098e-04,  0.00000000e+00,
  4.56073526e-04, 0.00000000e+00, -1.34525869e-03,  0.00000000e+00,
  3.31736561e-03, 0.00000000e+00, -7.19185940e-03,  0.00000000e+00,
  1.42027667e-02, 0.00000000e+00, -2.64156894e-02,  0.00000000e+00,
  4.84064735e-02, 0.00000000e+00, -9.62087505e-02,  0.00000000e+00,
  3.14878656e-01, 4.99999583e-01,  3.14878656e-01,  0.00000000e+00,
 -9.62087505e-02, 0.00000000e+00,  4.84064735e-02,  0.00000000e+00,
 -2.64156894e-02, 0.00000000e+00,  1.42027667e-02,  0.00000000e+00,
 -7.19185940e-03, 0.00000000e+00,  3.31736561e-03,  0.00000000e+00,
 -1.34525869e-03, 0.00000000e+00,  4.56073526e-04,  0.00000000e+00,
 -1.18017098e-04, 0.00000000e+00,  1.84483388e-05,
    },
    // clang-format on
};

constexpr struct {
    const float taps[19];
} FIR19_48kHz_16kHz{
    // clang-format off
    .taps = {
       4.97607585e-04,  0.00000000e+00, -4.47609220e-03,  0.00000000e+00,
       2.08614233e-02,  0.00000000e+00, -7.19429203e-02,  0.00000000e+00,
       3.05060082e-01,  4.99999799e-01,  3.05060082e-01,  0.00000000e+00,
      -7.19429203e-02,  0.00000000e+00,  2.08614233e-02,  0.00000000e+00,
      -4.47609220e-03,  0.00000000e+00,  4.97607585e-04,
    },
    // clang-format on
};

constexpr struct {
    const float taps[43];
} FIR43_48kHz_16kHz{
    // clang-format off
    .taps = {
       1.84483388e-05, 0.00000000e+00, -1.18017098e-04,  0.00000000e+00,
       4.56073526e-04, 0.00000000e+00, -1.34525869e-03,  0.00000000e+00,
       3.31736561e-03, 0.00000000e+00, -7.19185940e-03,  0.00000000e+00,
       1.42027667e-02, 0.00000000e+00, -2.64156894e-02,  0.00000000e+00,
       4.84064735e-02, 0.00000000e+00, -9.62087505e-02,  0.00000000e+00,
       3.14878656e-01, 4.99999583e-01,  3.14878656e-01,  0.00000000e+00,
      -9.62087505e-02, 0.00000000e+00,  4.84064735e-02,  0.00000000e+00,
      -2.64156894e-02, 0.00000000e+00,  1.42027667e-02,  0.00000000e+00,
      -7.19185940e-03, 0.00000000e+00,  3.31736561e-03,  0.00000000e+00,
      -1.34525869e-03, 0.00000000e+00,  4.56073526e-04,  0.00000000e+00,
      -1.18017098e-04, 0.00000000e+00,  1.84483388e-05,
    },
    // clang-format on
};

constexpr struct {
    const double a[4];
    const double b[5];
} IIR_48kHz_4kHz{
    .a = {-2.63862774, 2.76930979, -1.33928076, 0.24982167},
    .b = {0.00257643, 0.01030574, 0.01545861, 0.01030574, 0.00257643},
};

constexpr struct {
    const double a[4];
    const double b[5];
} IIR_4x_48kHz_4kHz{
    .a = {-3.6580603, 5.03143353, -3.0832283, 0.7101039},
    .b = {1.55517218e-05, 6.22068871e-05, 9.33103307e-05, 6.22068871e-05, 1.55517218e-05},
};

constexpr struct {
    const double a[4];
    const double b[5];
} IIR_4x_48kHz_16kHz{
    .a = {-2.638628, 2.769310, -1.339281, 0.249822},
    .b = {0.002576, 0.010306, 0.015459, 0.010306, 0.002576},
};

sn_debug::sn_debug() {
    INFO("sn-debug v0.0.0::simd");

    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

    configInput(PITCH_INPUT, "1V/octave pitch");
    configInput(TRIGGER_INPUT, "Trigger");

    configOutput(RAMP_OUTPUT, "Ramp");
    configOutput(REF_OUTPUT, "REF");
    configOutput(VCO_OUTPUT, "VCO");

    // float_4
    sn_υ.sn.recompute();
    sn_υ4.sn.recompute();
    sn_υ4_double.sn.recompute();
    sn_υ4d.sn.recompute();

    // sincos
    sn_υ_sincos.sn.recompute();
    sn_υ4_sincos.sn.recompute();
    sn_υ4_sincos4.sn.recompute();

    // FIR4
    {
        sn_υ4_fir100.sn.recompute();
        const auto &t = POLYPHASE_48kHz_18kHz_4x.taps;
        for (int i = 0; i < 25; i++) {
            sn_υ4_fir100.K[i] = float_4(t[3][i], t[2][i], t[1][i], t[0][i]);
        }
    }

    {
        sn_υ4_fir80.sn.recompute();
        const auto &t = POLYPHASE_48kHz_16kHz_4x.taps;
        for (int i = 0; i < 20; i++) {
            sn_υ4_fir80.K[i] = float_4(t[3][i], t[2][i], t[1][i], t[0][i]);
        }
    }

    {
        sn_υ4_fir64.sn.recompute();
        const auto &t = POLYPHASE64_48kHz_14kHz_4x.taps;
        for (int i = 0; i < 16; i++) {
            sn_υ4_fir64.K[i] = float_4(t[3][i], t[2][i], t[1][i], t[0][i]);
        }
    }

    // IIR
    sn_υ4_iir.sn.recompute();
    for (int i = 0; i < 16; i++) {
        sn_υ4_iir.lpf[i].setCoefficients(IIR_4x_48kHz_16kHz.b, IIR_4x_48kHz_16kHz.a);
        sn_υ4_iir.lpf[i].reset();
    }

    // LPF
    lpf_none.α = 0;
    lpf_none.φ = 0.0;
    lpf_none.φʼ = 0.0;
    lpf_none.ramp = false;

    lpf_iir.α = 0;
    lpf_iir.φ = 0.0;
    lpf_iir.φʼ = 0.0;
    lpf_iir.ramp = false;
    lpf_iir.iir.setCoefficients(IIR_48kHz_4kHz.b, IIR_48kHz_4kHz.a);
    lpf_iir.iir.reset();

    lpf_iir4.α = 0;
    lpf_iir4.φ = 0.0;
    lpf_iir4.φʼ = 0.0;
    lpf_iir4.ramp = false;
    lpf_iir4.iir.setCoefficients(IIR_4x_48kHz_4kHz.b, IIR_4x_48kHz_4kHz.a);
    lpf_iir4.iir.reset();

    lpf_fir100.α = 0;
    lpf_fir100.φ = 0.0;
    lpf_fir100.φʼ = 0.0;
    lpf_fir100.ramp = false;

    lpf_fir4x.α = 0;
    lpf_fir4x.φ = 0.0;
    lpf_fir4x.φʼ = 0.0;
    lpf_fir4x.ramp = false;
    for (int i = 0; i < 25; i++) {
        lpf_fir4x.K[i] = float_4(POLYPHASE_48kHz_4kHz_4x.taps[3][i],
                                 POLYPHASE_48kHz_4kHz_4x.taps[2][i],
                                 POLYPHASE_48kHz_4kHz_4x.taps[1][i],
                                 POLYPHASE_48kHz_4kHz_4x.taps[0][i]);
    }

    lpf_fir2x2.α = 0;
    lpf_fir2x2.φ = 0.0;
    lpf_fir2x2.φʼ = 0.0;
    lpf_fir2x2.ramp = false;
}

json_t *sn_debug::dataToJson() {
    json_t *root = json_object();

    json_object_set_new(root, "mode", json_string(MODES[mode].c_str()));

    return root;
}

void sn_debug::dataFromJson(json_t *root) {
    json_t *m = json_object_get(root, "mode");

    if (m) {
        std::string s(json_string_value(m));

        INFO(">>>> sn-debug::mode %s", s.c_str());

        if (s == MODES[BASELINE]) {
            mode = BASELINE;
        } else if (s == MODES[BASELINE_PER_CHANNEL]) {
            mode = BASELINE_PER_CHANNEL;
        } else if (s == MODES[BASELINE_STD_ARRAY]) {
            mode = BASELINE_STD_ARRAY;
        }

        if (s == MODES[SINE]) {
            mode = SINE;
        } else if (s == MODES[SINEF]) {
            mode = SINEF;
        } else if (s == MODES[SINE4]) {
            mode = SINE4;
        } else if (s == MODES[SINE_FAST]) {
            mode = SINE_FAST;
        } else if (s == MODES[SINE_LOOKUP]) {
            mode = SINE_LOOKUP;
        }

        if (s == MODES[SN_V]) {
            mode = SN_V;
        } else if (s == MODES[SN_V4]) {
            mode = SN_V4;
        } else if (s == MODES[SN_V4_DOUBLE]) {
            mode = SN_V4_DOUBLE;
        } else if (s == MODES[SN_V4D]) {
            mode = SN_V4D;
        }

        if (s == MODES[SN_V_SINCOS]) {
            mode = SN_V_SINCOS;
        } else if (s == MODES[SN_V4_SINCOS]) {
            mode = SN_V4_SINCOS;
        } else if (s == MODES[SN_V4_SINCOS4]) {
            mode = SN_V4_SINCOS4;
        }

        if (s == MODES[SN_V4_FIR100]) {
            mode = SN_V4_FIR100;
        } else if (s == MODES[SN_V4_FIR80]) {
            mode = SN_V4_FIR80;
        } else if (s == MODES[SN_V4_FIR64]) {
            mode = SN_V4_FIR64;
        }

        if (s == MODES[SN_V4_IIR]) {
            mode = SN_V4_IIR;
        }

        if (s == MODES[LPF_NONE]) {
            mode = LPF_NONE;
        } else if (s == MODES[LPF_IIR]) {
            mode = LPF_IIR;
        } else if (s == MODES[LPF_IIR4]) {
            mode = LPF_IIR4;
        } else if (s == MODES[LPF_FIR100]) {
            mode = LPF_FIR100;
        } else if (s == MODES[LPF_FIR4x]) {
            mode = LPF_FIR4x;
        } else if (s == MODES[LPF_FIR2x2]) {
            mode = LPF_FIR2x2;
        }
    }
}

void sn_debug::process(const ProcessArgs &args) {
    switch (mode) {
    case BASELINE:
        process_baseline(args);
        break;

    case BASELINE_PER_CHANNEL:
        process_baseline_per_channel(args);
        break;

    case BASELINE_STD_ARRAY:
        process_baseline_std_array(args);
        break;

    case SINE:
        process_sine(args);
        break;

    case SINEF:
        process_sinef(args);
        break;

    case SINE4:
        process_sine4(args);
        break;

    case SINE_FAST:
        process_sine_fast(args);
        break;

    case SINE_LOOKUP:
        process_sine_lookup(args);
        break;

    case SN_V:
        process_sn_υ(args);
        break;

    case SN_V4:
        process_sn_υ4(args);
        break;

    case SN_V4_DOUBLE:
        process_sn_υ4_double(args);
        break;

    case SN_V4D:
        process_sn_υ4d(args);
        break;

    case SN_V_SINCOS:
        process_sn_υ_sincos(args);
        break;

    case SN_V4_SINCOS:
        process_sn_υ4_sincos(args);
        break;

    case SN_V4_SINCOS4:
        process_sn_υ4_sincos4(args);
        break;

    case SN_V4_FIR100:
        process_sn_υ4_fir100(args);
        break;

    case SN_V4_FIR80:
        process_sn_υ4_fir80(args);
        break;

    case SN_V4_FIR64:
        process_sn_υ4_fir64(args);
        break;

    case SN_V4_IIR:
        process_sn_υ4_iir(args);
        break;

    case LPF_NONE:
        process_lpf_none(args);
        break;

    case LPF_IIR:
        process_lpf_iir(args);
        break;

    case LPF_IIR4:
        process_lpf_iir4(args);
        break;

    case LPF_FIR100:
        process_lpf_fir100(args);
        break;

    case LPF_FIR4x:
        process_lpf_fir4x(args);
        break;

    case LPF_FIR2x2:
        process_lpf_fir2x2(args);
        break;
    }
}

void sn_debug::process_baseline(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    uint32_t δα = static_cast<uint32_t>((200.0 / args.sampleRate) * TWO_TO_32);

    baseline.α += δα;
    bool msb = (baseline.α >> 31) & 1;
    uint32_t ramp = baseline.α & 0x7FFFFFFF;
    if (msb) {
        ramp = MAX_RAMP - ramp;
    }

    double normalized = (static_cast<double>(ramp) / static_cast<double>(MAX_RAMP)) * 2.0 - 1.0;
    float out = normalized * 5.0f;

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);
    }

    outputs[VCO_OUTPUT].setChannels(16);

    for (int ch = 0; ch < 16; ch++) {
        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_baseline_per_channel(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    uint32_t δα = static_cast<uint32_t>((200.0 / args.sampleRate) * TWO_TO_32);

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        baseline_per_channel.α[ch] += δα;

        bool msb = (baseline_per_channel.α[ch] >> 31) & 1;
        uint32_t ramp = baseline_per_channel.α[ch] & 0x7FFFFFFF;
        if (msb) {
            ramp = MAX_RAMP - ramp;
        }

        double normalized = (static_cast<double>(ramp) / static_cast<double>(MAX_RAMP)) * 2.0 - 1.0;
        float out = normalized * 5.0f;

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_baseline_std_array(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;
    uint32_t δα = static_cast<uint32_t>((200.0 / args.sampleRate) * TWO_TO_32);

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        baseline_std_array.α[ch] += δα;

        bool msb = (baseline_std_array.α[ch] >> 31) & 1;
        uint32_t ramp = baseline_std_array.α[ch] & 0x7FFFFFFF;
        if (msb) {
            ramp = MAX_RAMP - ramp;
        }

        double normalized = (static_cast<double>(ramp) / static_cast<double>(MAX_RAMP)) * 2.0 - 1.0;
        float out = normalized * 5.0f;

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sine(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sine.φ[ch] += δφ;

        const double α = 2.0 * M_PI * sine.φ[ch];
        const float out = 5.0f * std::sin(α);

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sinef(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sine.φ[ch] += δφ;

        const float α = 2.0 * M_PI * sine.φ[ch];
        const float out = 5.0f * std::sinf(α);

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sine4(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sine.φ[ch] += δφ;

        const double α = 2.0 * M_PI * sine.φ[ch];
        const float out = 5.0f * rack::simd::sin(α);

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sine_fast(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sine.φ[ch] += δφ;

        while (sine.φ[ch] >= 1.0) {
            sine.φ[ch] -= 1.0;
        }

        const float α = static_cast<float>(sine.φ[ch]);

        float cosα = α;
        cosα -= 0.25f + std::floor(cosα + 0.25f);
        cosα *= 16.0f * (std::abs(cosα) - 0.5f);
        cosα += 0.224f * α * (std::abs(cosα) - 1.0f);

        const float out = 5.0f * cosα;

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sine_lookup(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sine.φ[ch] += δφ;
        while (sine.φ[ch] >= 1.0) {
            sine.φ[ch] -= 1.0;
        }

        uint32_t α = static_cast<uint32_t>(sine.φ[ch] * 4294967296.0);                // 2^32
        const double sine = static_cast<double>(get_sine32_linear(α)) / 2147483646.0; // i.e. double(AC);
        const float out = 5.0f * sine;

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sn_υ(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ.φ[ch] += δφ;

        const double α = 2.0 * M_PI * sn_υ.φ[ch];
        const float out = 5.0f * sn_υ.sn.υ(α);

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sn_υ4(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const float f = 200.0;
    const float δt = args.sampleTime;
    const float δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4.φ[ch] += δφ;

        const float α = 2.0 * M_PI * sn_υ4.φ[ch];
        const float_4 out = 5.0f * sn_υ4.sn.υ4(α, δφ);

        outputs[VCO_OUTPUT].setVoltage(out[0], ch);
    }
}

void sn_debug::process_sn_υ4_double(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4.φ[ch] += δφ;

        const double α = 2.0 * M_PI * sn_υ4.φ[ch];
        const float_4 out = 5.0f * sn_υ4_double.sn.υ4(α, δφ);

        outputs[VCO_OUTPUT].setVoltage(out[0], ch);
    }
}

void sn_debug::process_sn_υ4d(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const double δφ = f * δt;

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4d.φ[ch] += δφ;

        const double α = 2.0 * M_PI * sn_υ4d.φ[ch];
        const float_4 out = 5.0f * sn_υ4d.sn.υ4(α, δφ);

        outputs[VCO_OUTPUT].setVoltage(out[0], ch);
    }
}

void sn_debug::process_sn_υ_sincos(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ_sincos.φ[ch] += δφ;

        const float out = 5.0f * sn_υ_sincos.sn.υ_sincos(sn_υ_sincos.φ[ch]);

        outputs[VCO_OUTPUT].setVoltage(out, ch);
    }
}

void sn_debug::process_sn_υ4_sincos(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_sincos.φ[ch] += δφ;

        const float_4 out = 5.0f * sn_υ4_sincos.sn.υ4_sincos(sn_υ4_sincos.φ[ch], δφ);

        outputs[VCO_OUTPUT].setVoltage(out[0], ch);
    }
}

void sn_debug::process_sn_υ4_sincos4(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 200.0;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_sincos4.φ[ch] += δφ;

        const float_4 out = 5.0f * sn_υ4_sincos4.sn.υ4_sincos4(sn_υ4_sincos4.φ[ch], δφ);

        outputs[VCO_OUTPUT].setVoltage(out[0], ch);
    }
}

void sn_debug::process_sn_υ4_fir100(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 12543.85;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_fir100.φ[ch] += δφ;

        const float_4 in = sn_υ4_fir100.sn.υ4_sincos4(sn_υ4_fir100.φ[ch], δφ);

        // FIR
        sn_υ4_fir100.head[ch] = (sn_υ4_fir100.head[ch] == 0) ? 24 : sn_υ4_fir100.head[ch] - 1;

        sn_υ4_fir100.history[ch][sn_υ4_fir100.head[ch]] = in;
        sn_υ4_fir100.history[ch][sn_υ4_fir100.head[ch] + 25] = in;

        const float_4 *x = &sn_υ4_fir100.history[ch][sn_υ4_fir100.head[ch]];

        float_4 a = 0.f;
        float_4 b = 0.f;
        float_4 c = 0.f;
        float_4 d = 0.f;

        for (int i = 0; i < 24; i += 4) {
            a += sn_υ4_fir100.K[i] * x[i];
            b += sn_υ4_fir100.K[i + 1] * x[i + 1];
            c += sn_υ4_fir100.K[i + 2] * x[i + 2];
            d += sn_υ4_fir100.K[i + 3] * x[i + 3];
        }

        a += sn_υ4_fir100.K[24] * x[24];
        a += b;
        a += c + d;

        outputs[VCO_OUTPUT].setVoltage(5.0f * (a[0] + a[1] + a[2] + a[3]), ch);
    }
}

void sn_debug::process_sn_υ4_fir80(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 12543.85;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_fir80.φ[ch] += δφ;

        const float_4 in = sn_υ4_fir80.sn.υ4_sincos4(sn_υ4_fir80.φ[ch], δφ);

        // FIR
        sn_υ4_fir80.head[ch] = (sn_υ4_fir80.head[ch] == 0) ? 19 : sn_υ4_fir80.head[ch] - 1;

        sn_υ4_fir80.history[ch][sn_υ4_fir80.head[ch]] = in;
        sn_υ4_fir80.history[ch][sn_υ4_fir80.head[ch] + 20] = in;

        const float_4 *x = &sn_υ4_fir80.history[ch][sn_υ4_fir80.head[ch]];

        float_4 a = 0.f;
        float_4 b = 0.f;
        float_4 c = 0.f;
        float_4 d = 0.f;

        for (int i = 0; i < 19; i += 4) {
            a += sn_υ4_fir80.K[i] * x[i];
            b += sn_υ4_fir80.K[i + 1] * x[i + 1];
            c += sn_υ4_fir80.K[i + 2] * x[i + 2];
            d += sn_υ4_fir80.K[i + 3] * x[i + 3];
        }

        a += sn_υ4_fir80.K[19] * x[19];
        a += b;
        a += c + d;

        outputs[VCO_OUTPUT].setVoltage(5.0f * (a[0] + a[1] + a[2] + a[3]), ch);
    }
}

void sn_debug::process_sn_υ4_fir64(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 12543.85;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_fir64.φ[ch] += δφ;

        const float_4 in = sn_υ4_fir64.sn.υ4_sincos4(sn_υ4_fir64.φ[ch], δφ);

        // FIR
        sn_υ4_fir64.head[ch] = (sn_υ4_fir64.head[ch] == 0) ? 15 : sn_υ4_fir64.head[ch] - 1;

        sn_υ4_fir64.history[ch][sn_υ4_fir64.head[ch]] = in;
        sn_υ4_fir64.history[ch][sn_υ4_fir64.head[ch] + 16] = in;

        const float_4 *x = &sn_υ4_fir64.history[ch][sn_υ4_fir64.head[ch]];

        float_4 a = 0.f;
        float_4 b = 0.f;
        float_4 c = 0.f;
        float_4 d = 0.f;

        for (int i = 0; i < 15; i += 4) {
            a += sn_υ4_fir64.K[i + 0] * x[i + 0];
            b += sn_υ4_fir64.K[i + 1] * x[i + 1];
            c += sn_υ4_fir64.K[i + 2] * x[i + 2];
            d += sn_υ4_fir64.K[i + 3] * x[i + 3];
        }

        a += sn_υ4_fir64.K[15] * x[15];
        a += b;
        a += c + d;

        outputs[VCO_OUTPUT].setVoltage(5.0f * (a[0] + a[1] + a[2] + a[3]), ch);
    }
}

void sn_debug::process_sn_υ4_iir(const ProcessArgs &args) {
    int channels = inputs[PITCH_INPUT].isConnected() ? inputs[PITCH_INPUT].getChannels() : CHANNELS;

    const double f = 12543.85;
    const double δt = args.sampleTime;
    const uint32_t δφ = static_cast<uint32_t>(std::llround(f * δt * 4294967296.0));

    outputs[VCO_OUTPUT].setChannels(channels);

    for (int ch = 0; ch < channels; ch++) {
        inputs[PITCH_INPUT].getPolyVoltage(ch);

        sn_υ4_iir.φ[ch] += δφ;

        const float_4 in = sn_υ4_iir.sn.υ4_sincos4(sn_υ4_iir.φ[ch], δφ);

        // IIR
        float out;

        sn_υ4_iir.lpf[ch].process(in[0]);
        sn_υ4_iir.lpf[ch].process(in[1]);
        sn_υ4_iir.lpf[ch].process(in[2]);
        out = sn_υ4_iir.lpf[ch].process(in[3]);

        outputs[VCO_OUTPUT].setVoltage(5.0f * out, ch);
    }
}

void sn_debug::process_lpf_none(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);

    // ... ramp
    {
        const double δt = 1.0 / static_cast<double>(args.sampleRate);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_none.ramp) {
            lpf_none.α += 0;
            lpf_none.ramp = true;
        }

        if (lpf_none.ramp) {
            if (δα >= UINT32_MAX - lpf_none.α) {
                lpf_none.α = 0; // UINT32_MAX;
                lpf_none.ramp = false;
            } else {
                lpf_none.α += δα;
            }
        } else {
            lpf_none.α += 0;
        }

        double out = (static_cast<double>(lpf_none.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = (1.0 / static_cast<double>(args.sampleRate));
        const double δφ = f * δt;

        lpf_none.φ += δφ;

        const double ref = std::sin(2.0 * M_PI * lpf_none.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... sine
    {
        const double δt = (1.0 / static_cast<double>(args.sampleRate));
        const double δφ = f * δt;

        lpf_none.φʼ += δφ;

        const double out = std::sin(2.0 * M_PI * lpf_none.φʼ);

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

void sn_debug::process_lpf_iir(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);

    // ... ramp
    {
        const double δt = 1.0 / static_cast<double>(args.sampleRate);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_iir.ramp) {
            lpf_iir.α += 0;
            lpf_iir.ramp = true;
        }

        if (lpf_iir.ramp) {
            if (δα >= UINT32_MAX - lpf_iir.α) {
                lpf_iir.α = 0; // UINT32_MAX;
                lpf_iir.ramp = false;
            } else {
                lpf_iir.α += δα;
            }
        } else {
            lpf_iir.α += 0;
        }

        double out = (static_cast<double>(lpf_iir.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = (1.0 / static_cast<double>(args.sampleRate));
        const double δφ = f * δt;

        lpf_iir.φ += δφ;

        const double ref = std::sin(2.0 * M_PI * lpf_iir.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... sine
    {
        const double δt = (1.0 / static_cast<double>(args.sampleRate));
        const double δφ = f * δt;

        lpf_iir.φʼ += δφ;

        const double v = std::sin(2.0 * M_PI * lpf_iir.φʼ);
        const double out = lpf_iir.iir.process(v);

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

void sn_debug::process_lpf_iir4(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);
    const double oversample = 4.0;

    // ... ramp
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_iir4.ramp) {
            lpf_iir4.α += 0;
            lpf_iir4.ramp = true;
        }

        if (lpf_iir4.ramp) {
            if (δα >= UINT32_MAX - lpf_iir4.α) {
                lpf_iir4.α = 0; // UINT32_MAX;
                lpf_iir4.ramp = false;
            } else {
                lpf_iir4.α += δα;
            }
        } else {
            lpf_iir4.α += 0;
        }

        double out = (static_cast<double>(lpf_iir4.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double δφ = f * δt;

        lpf_iir4.φ += δφ;
        if (lpf_iir4.φ >= 1.0) {
            lpf_iir4.φ -= 1.0;
        }

        const double ref = std::sin(2.0 * M_PI * lpf_iir4.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... sine
    {
        const double δt = static_cast<double>(args.sampleTime) / oversample;
        const double δφ = f * δt;

        double v;
        double out;

        for (int i = 0; i < 4; i++) {
            lpf_iir4.φʼ += δφ;
            if (lpf_iir4.φʼ >= 1.0) {
                lpf_iir4.φʼ -= 1.0;
            }

            v = std::sin(2.0 * M_PI * lpf_iir4.φʼ);
            out = lpf_iir4.iir.process(v);
        }

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

void sn_debug::process_lpf_fir100(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);

    // ... ramp
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_fir100.ramp) {
            lpf_fir100.α += 0;
            lpf_fir100.ramp = true;
        }

        if (lpf_fir100.ramp) {
            if (δα >= UINT32_MAX - lpf_fir100.α) {
                lpf_fir100.α = 0; // UINT32_MAX;
                lpf_fir100.ramp = false;
            } else {
                lpf_fir100.α += δα;
            }
        } else {
            lpf_fir100.α += 0;
        }

        double out = (static_cast<double>(lpf_fir100.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double δφ = f * δt;

        lpf_fir100.φ += δφ;
        if (lpf_fir100.φ >= 1.0) {
            lpf_fir100.φ -= 1.0;
        }

        const double ref = std::sin(2.0 * M_PI * lpf_fir100.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... sine
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double δφ = f * δt;

        lpf_fir100.φʼ += δφ;
        if (lpf_fir100.φʼ >= 1.0) {
            lpf_fir100.φʼ -= 1.0;
        }

        const double v = std::sin(2.0 * M_PI * lpf_fir100.φʼ);

        for (int k = 99; k > 0; --k) {
            lpf_fir100.state[k] = lpf_fir100.state[k - 1];
        }

        lpf_fir100.state[0] = v;

        double out = 0.0;
        for (int k = 0; k < 100; ++k) {
            out += FIR100_48kHz_4kHz.taps[k] * lpf_fir100.state[k];
        }

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

void sn_debug::process_lpf_fir4x(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);
    const double oversample = 4.0;

    // ... ramp
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_fir100.ramp) {
            lpf_fir4x.α += 0;
            lpf_fir4x.ramp = true;
        }

        if (lpf_fir4x.ramp) {
            if (δα >= UINT32_MAX - lpf_fir4x.α) {
                lpf_fir4x.α = 0; // UINT32_MAX;
                lpf_fir4x.ramp = false;
            } else {
                lpf_fir4x.α += δα;
            }
        } else {
            lpf_fir4x.α += 0;
        }

        double out = (static_cast<double>(lpf_fir4x.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double δφ = f * δt;

        lpf_fir4x.φ += δφ;
        if (lpf_fir4x.φ >= 1.0) {
            lpf_fir4x.φ -= 1.0;
        }

        const double ref = std::sin(2.0 * M_PI * lpf_fir4x.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... sine
    {
        const double δt = static_cast<double>(args.sampleTime) / oversample;
        const double δφ = f * δt;
        const double φ = lpf_fir4x.φʼ;

        const double v0 = std::sin(2.0 * M_PI * (φ + 1.0 * δφ));
        const double v1 = std::sin(2.0 * M_PI * (φ + 2.0 * δφ));
        const double v2 = std::sin(2.0 * M_PI * (φ + 3.0 * δφ));
        const double v3 = std::sin(2.0 * M_PI * (φ + 4.0 * δφ));

        const float_4 v = {static_cast<float>(v0),
                           static_cast<float>(v1),
                           static_cast<float>(v2),
                           static_cast<float>(v3)};

        lpf_fir4x.φʼ += 4.0 * δφ;
        lpf_fir4x.φʼ -= std::floor(lpf_fir4x.φʼ);

        // FIR
        lpf_fir4x.head = (lpf_fir4x.head == 0) ? 24 : lpf_fir4x.head - 1;
        lpf_fir4x.history[lpf_fir4x.head] = v;
        lpf_fir4x.history[lpf_fir4x.head + 25] = v;

        const float_4 *x = &lpf_fir4x.history[lpf_fir4x.head];

        float_4 a = 0.f;
        float_4 b = 0.f;
        float_4 c = 0.f;
        float_4 d = 0.f;

        for (int i = 0; i < 24; i += 4) {
            a += lpf_fir4x.K[i] * x[i];
            b += lpf_fir4x.K[i + 1] * x[i + 1];
            c += lpf_fir4x.K[i + 2] * x[i + 2];
            d += lpf_fir4x.K[i + 3] * x[i + 3];
        }

        a += lpf_fir4x.K[24] * x[24];
        a += b;
        a += c + d;

        float out = a[0] + a[1] + a[2] + a[3];

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

void sn_debug::process_lpf_fir2x2(const ProcessArgs &args) {
    const bool triggered = trigger.processEvent(inputs[TRIGGER_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED;
    const double pitch = static_cast<double>(inputs[PITCH_INPUT].getVoltage());
    const double f = static_cast<double>(dsp::FREQ_C4) * std::pow(2.0, pitch);
    const double oversample = 4.0;

    // ... ramp
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double ramp = 0.350;      // 350ms
        const double rate = 1.0 / ramp; // Hz
        const uint32_t δα = static_cast<uint32_t>((rate * δt) * TWO_TO_32);

        if (triggered && !lpf_fir100.ramp) {
            lpf_fir2x2.α += 0;
            lpf_fir2x2.ramp = true;
        }

        if (lpf_fir2x2.ramp) {
            if (δα >= UINT32_MAX - lpf_fir2x2.α) {
                lpf_fir2x2.α = 0; // UINT32_MAX;
                lpf_fir2x2.ramp = false;
            } else {
                lpf_fir2x2.α += δα;
            }
        } else {
            lpf_fir2x2.α += 0;
        }

        double out = (static_cast<double>(lpf_fir2x2.α) / TWO_TO_32) * 2.0 - 1.0;

        outputs[RAMP_OUTPUT].setChannels(1);
        outputs[RAMP_OUTPUT].setVoltage(static_cast<float>(10.0 * out));
    }

    // ... reference
    {
        const double δt = static_cast<double>(args.sampleTime);
        const double δφ = f * δt;

        lpf_fir2x2.φ += δφ;
        if (lpf_fir2x2.φ >= 1.0) {
            lpf_fir2x2.φ -= 1.0;
        }

        const double ref = std::sin(2.0 * M_PI * lpf_fir2x2.φ);

        outputs[REF_OUTPUT].setChannels(1);
        outputs[REF_OUTPUT].setVoltage(static_cast<float>(5.0 * ref));
    }

    // ... 2x2 half-band FIR filters
    {
        const double δt = (1.0 / static_cast<double>(args.sampleRate)) / oversample;
        const double δφ = f * δt / 4;
        double out = 0.0;

        for (int i = 0; i < 4; i++) {
            lpf_fir2x2.φʼ += δφ;
            if (lpf_fir2x2.φ >= 1.0) {
                lpf_fir2x2.φ -= 1.0;
            }

            const double v = std::sin(2.0 * M_PI * lpf_fir2x2.φʼ);

            // ... first half-band filter
            for (int k = 18; k > 0; --k) {
                lpf_fir2x2.state1[k] = lpf_fir2x2.state1[k - 1];
            }

            lpf_fir2x2.state1[0] = v;

            double out1 = 0.0;
            for (int k = 0; k < 19; ++k) {
                out1 += FIR19_48kHz_4kHz.taps[k] * lpf_fir2x2.state1[k];
            }

            // ... second half-band filter
            for (int k = 42; k > 0; --k) {
                lpf_fir2x2.state2[k] = lpf_fir2x2.state2[k - 1];
            }

            lpf_fir2x2.state2[0] = out1;

            double out2 = 0.0;
            for (int k = 0; k < 43; ++k) {
                out2 += FIR43_48kHz_4kHz.taps[k] * lpf_fir2x2.state2[k];
            }

            out = out2;
        }

        outputs[VCO_OUTPUT].setChannels(1);
        outputs[VCO_OUTPUT].setVoltage(static_cast<float>(5.0 * out));
    }
}

sn_debugWidget::sn_debugWidget(sn_debug *module) {
    setModule(module);
    setPanel(createPanel(asset::plugin(pluginInstance, "res/sn-debug.svg"),
                         asset::plugin(pluginInstance, "res/sn-debug-dark.svg")));

    addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

    addInput(createInputCentered<ThemedPJ301MPort>(SN_DEBUG_PITCH, module, sn_debug::PITCH_INPUT));
    addInput(createInputCentered<ThemedPJ301MPort>(SN_DEBUG_TRIGGER, module, sn_debug::TRIGGER_INPUT));

    addOutput(createOutputCentered<ThemedPJ301MPort>(SN_DEBUG_RAMP, module, sn_debug::RAMP_OUTPUT));
    addOutput(createOutputCentered<ThemedPJ301MPort>(SN_DEBUG_REF_VCO, module, sn_debug::REF_OUTPUT));
    addOutput(createOutputCentered<ThemedPJ301MPort>(SN_DEBUG_OUTPUT_VCO, module, sn_debug::VCO_OUTPUT));
}

void sn_debugWidget::appendContextMenu(Menu *menu) {
    sn_debug *module = getModule<sn_debug>();

    menu->addChild(new MenuSeparator);
    menu->addChild(createMenuLabel("sn-debug settings"));

    menu->addChild(createIndexPtrSubmenuItem("mode",
                                             MODES,
                                             &module->mode));
}

Model *model_sn_debug = createModel<sn_debug, sn_debugWidget>("sn-debug");
