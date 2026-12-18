#include <chrono>

#include "plugin.hpp"
#include <rack.hpp>

#include "piano/shim.hpp"

namespace sn_piano {
    template <typename Derived> struct mixin : dsp::MidiGenerator<16> {
        void onMessage(const midi::Message &message) override { static_cast<Derived *>(this)->onMIDI(message); }
    };

    struct sn_piano : rack::Module, mixin<sn_piano> {
        enum ParamId {
            LEVEL_PARAM,
            PARAMS_LEN,
        };

        enum InputId {
            PITCH_INPUT,
            GATE_INPUT,
            VELOCITY_INPUT,
            PEDAL_INPUT,
            DEBUG_INPUT,
            INPUTS_LEN,
        };

        enum OutputId {
            LEFT_OUTPUT,
            RIGHT_OUTPUT,
            RECORD_OUTPUT,
            OUTPUTS_LEN,
        };

        enum LightId {
            WARNING_LED,
            LIGHTS_LEN,
        };

        sn_piano();
        virtual ~sn_piano();

        json_t *dataToJson() override;
        void dataFromJson(json_t *) override;
        void onSampleRateChange(const SampleRateChangeEvent &e) override;
        void onMIDI(const midi::Message &message);
        void process(const ProcessArgs &args) override;

        void setResampling(RESAMPLE resampling);

        dsp::SchmittTrigger gate[16];
        dsp::SchmittTrigger pedal;
        dsp::SchmittTrigger debug;

        Shim shim;

        uint8_t notes[16];
        RESAMPLE resampling = SPEEX;

        struct {
            std::chrono::time_point<std::chrono::steady_clock> start;
            bool done;
        } record;
    };

    struct sn_pianoWidget : rack::ModuleWidget {
        sn_pianoWidget(sn_piano *);

        void appendContextMenu(rack::Menu *) override;
    };

}; // namespace sn_piano
