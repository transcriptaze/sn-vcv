#include "../plugin.hpp"
#include "../sn.hpp"
#include "../sn_double.hpp"

struct FIR64 {
    rack::simd::float_4 K[16] = {};
    rack::simd::float_4 history[32] = {};
    int head = 0;
};

struct sn_debug : Module {
    static const int CHANNELS;
    static const float VELOCITY;

    enum MODE {
        BASELINE,
        BASELINE_PER_CHANNEL,
        BASELINE_STD_ARRAY,
        SINE,
        SINEF,
        SINE4,
        SINE_FAST,
        SINE_LOOKUP,
        SN_V,
        SN_V4,
        SN_V4_DOUBLE,
        SN_V4D,
        SN_V_SINCOS,
        SN_V4_SINCOS,
        SN_V4_SINCOS4,
        SN_V4_FIR100,
        SN_V4_FIR80,
        SN_V4_FIR64,
        SN_V4_IIR,
        LPF_NONE,
        LPF_IIR,
        LPF_IIR4,
        LPF_FIR100,
        LPF_FIR4x,
        LPF_FIR2x2,
    };

    enum ParamId {
        PARAMS_LEN
    };

    enum InputId {
        PITCH_INPUT,
        TRIGGER_INPUT,
        INPUTS_LEN
    };

    enum OutputId {
        VCO_OUTPUT,
        REF_OUTPUT,
        RAMP_OUTPUT,
        OUTPUTS_LEN
    };

    enum LightId {
        LIGHTS_LEN
    };

    sn_debug();

    json_t *dataToJson() override;
    void dataFromJson(json_t *) override;
    void process(const ProcessArgs &args) override;

    void process_baseline(const ProcessArgs &args);
    void process_baseline_per_channel(const ProcessArgs &args);
    void process_baseline_std_array(const ProcessArgs &args);

    void process_sine(const ProcessArgs &args);
    void process_sinef(const ProcessArgs &args);
    void process_sine4(const ProcessArgs &args);
    void process_sine_fast(const ProcessArgs &args);
    void process_sine_lookup(const ProcessArgs &args);

    void process_sn_υ(const ProcessArgs &args);
    void process_sn_υ4(const ProcessArgs &args);
    void process_sn_υ4_double(const ProcessArgs &args);
    void process_sn_υ4d(const ProcessArgs &args);

    void process_sn_υ_sincos(const ProcessArgs &args);
    void process_sn_υ4_sincos(const ProcessArgs &args);
    void process_sn_υ4_sincos4(const ProcessArgs &args);

    void process_sn_υ4_fir100(const ProcessArgs &args);
    void process_sn_υ4_fir80(const ProcessArgs &args);
    void process_sn_υ4_fir64(const ProcessArgs &args);

    void process_sn_υ4_iir(const ProcessArgs &args);

    void process_lpf_none(const ProcessArgs &args);
    void process_lpf_iir(const ProcessArgs &args);
    void process_lpf_iir4(const ProcessArgs &args);
    void process_lpf_fir100(const ProcessArgs &args);
    void process_lpf_fir4x(const ProcessArgs &args);
    void process_lpf_fir2x2(const ProcessArgs &args);

    dsp::SchmittTrigger trigger;

    MODE mode = BASELINE;
    double φ[16] = {};
    struct SN sn = SN(0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0);

    struct {
        uint32_t α = 0;
    } baseline;

    struct {
        uint32_t α[16] = {};
    } baseline_per_channel;

    struct {
        std::array<uint32_t, 16> α = {};
    } baseline_std_array;

    struct {
        double φ[16] = {};
    } sine;

    struct {
        float φ[16] = {};
    } sine4;

    struct {
        float φ[16] = {};
    } sine_fast;

    struct {
        double φ[16] = {};
    } sine_lookup;

    struct {
        double φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ;

    struct {
        float φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ4;

    struct {
        double φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ4_double;

    struct {
        double φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ4d;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ_sincos;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ4_sincos;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
    } sn_υ4_sincos4;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);

        rack::simd::float_4 K[25] = {};
        rack::simd::float_4 history[16][50] = {};
        int head[16] = {};
    } sn_υ4_fir100;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);

        rack::simd::float_4 K[20] = {};
        rack::simd::float_4 history[16][40] = {};
        int head[16] = {};
    } sn_υ4_fir80;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);

        rack::simd::float_4 K[16] = {};
        rack::simd::float_4 history[16][32] = {};
        int head[16] = {};
    } sn_υ4_fir64;

    struct {
        uint32_t φ[16] = {};
        struct SN sn = SN(0.9f, 0.f, 1.f, 0.6f, 0.4f, 0.f, 1.f);
        dsp::IIRFilter<5, 5, double> lpf[16];
    } sn_υ4_iir;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;
    } lpf_none;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;

        dsp::IIRFilter<5, 5, double> iir;
    } lpf_iir;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;

        dsp::IIRFilter<5, 5, double> iir;
    } lpf_iir4;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;

        std::array<float, 100> state{};
    } lpf_fir100;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;

        rack::simd::float_4 K[25] = {};
        rack::simd::float_4 history[50] = {};
        int head;
    } lpf_fir4x;

    struct {
        uint32_t α;
        double φ;
        double φʼ;
        bool ramp;

        std::array<float, 19> state1{};
        std::array<float, 43> state2{};
    } lpf_fir2x2;
};

struct sn_debugWidget : ModuleWidget {
    sn_debugWidget(sn_debug *);

    void appendContextMenu(Menu *) override;
};
