#include <string>

#include "../lib/sine.hpp"
#include "sn-debug.hpp"

using rack::simd::float_4;

const int sn_debug::CHANNELS = 1;
const float sn_debug::VELOCITY = 1.0f;

const auto SN_DEBUG_INPUT_PITCH = mm2px(Vec(7.33, 36.25));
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
};

// baseline
constexpr double TWO_TO_32 = 4294967296.0; // 2^32
constexpr uint32_t MAX_RAMP = 2147483647U;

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

sn_debugWidget::sn_debugWidget(sn_debug *module) {
    setModule(module);
    setPanel(createPanel(asset::plugin(pluginInstance, "res/sn-debug.svg"),
                         asset::plugin(pluginInstance, "res/sn-debug-dark.svg")));

    addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

    addInput(createInputCentered<ThemedPJ301MPort>(SN_DEBUG_INPUT_PITCH, module, sn_debug::PITCH_INPUT));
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
