#include <chrono>
#include <functional>
#include <memory>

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

        void init();
        void setResampling(RESAMPLE resampling);
        void setVelocityGamma(double gamma);
        void setReverb(bool enabled);
        void setResonance(bool enabled);

        dsp::SchmittTrigger gate[16];
        dsp::SchmittTrigger pedal;
        dsp::SchmittTrigger debug;

        std::shared_ptr<Shim> shim;
        std::mutex guard;

        uint8_t notes[16];

        struct {
            RESAMPLE resampling = SPEEX;
            preset::Preset preset = {};
            piano::Options options = {};

            double velocity_gamma = 1.0;
            bool reverb = true;
            bool resonance = true;
        } settings;

        double elapsed = 0.0;
    };

    struct sn_pianoWidget : rack::ModuleWidget {
        sn_pianoWidget(sn_piano *);

        void appendContextMenu(rack::Menu *) override;
    };

    struct VelocityGamma : ui::TextField {
        double gamma = 1.0;
        double min = GAMMA_MIN;
        double max = GAMMA_MAX;
        std::function<void(double)> callback;

        VelocityGamma(double value, double min, double max, float width, std::function<void(double)> cb = nullptr)
            : callback(std::move(cb)) {
            this->gamma = value;
            this->min = min;
            this->max = max;

            box.size.x = width;
            text = string::f("%.4g", gamma);
        }

        void onSelectKey(const SelectKeyEvent &e) override {
            if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
                char *end = nullptr;
                double parsed = std::strtof(text.c_str(), &end);

                if (end != text.c_str() && std::isfinite(parsed)) {
                    gamma = std::min(std::max(parsed, min), max);
                    if (callback) {
                        callback(gamma);
                    }
                }

                text = string::f("%.4g", gamma);

                e.consume(this);
                return;
            }

            ui::TextField::onSelectKey(e);
        }
    };

    struct VelocityGammaWidget : widget::Widget {
        VelocityGammaWidget(double gamma, double min, double max, std::function<void(double)> callback = nullptr) {
            std::string labelText = "Velocity\u00A0gamma";
            float width = 180.f;
            box.size = Vec(width, 20.f);

            auto *lbl = new ui::Label;
            lbl->text = labelText;
            lbl->box.pos = Vec(0.f, 0.f);
            lbl->box.size = Vec(120.f, 20.f);
            addChild(lbl);

            auto *field = new VelocityGamma(gamma, min, max, width - 128.f, callback);
            field->box.pos = Vec(120.f, 0.f);
            field->box.size.y = 20.f;
            addChild(field);
        }
    };

}; // namespace sn_piano
