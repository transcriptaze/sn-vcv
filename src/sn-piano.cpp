#include <algorithm>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

#include "plugin.hpp"

#include "sn-piano.hpp"

using namespace rack;

const auto SN_PIANO_INPUT_PITCH = mm2px(Vec(7.33, 23.24));
const auto SN_PIANO_INPUT_GATE = mm2px(Vec(7.33, 36.25));
const auto SN_PIANO_INPUT_VELOCITY = mm2px(Vec(7.33, 49.27));
const auto SN_PIANO_INPUT_PEDAL = mm2px(Vec(7.33, 62.28));
const auto SN_PIANO_OUTPUT_LEFT = mm2px(Vec(7.33, 114.34));
const auto SN_PIANO_OUTPUT_RIGHT = mm2px(Vec(18.07, 114.34));
const auto SN_PIANO_PARAM_LEVEL = mm2px(Vec(12.7, 78.55));
const auto SN_PIANO_LIGHT_WARNING = mm2px(Vec(12.7, 100.05));
const auto SN_PIANO_INPUT_DEBUG = mm2px(Vec(18.07, 15.24));

namespace sn_piano {
    sn_piano::sn_piano() {
        INFO("sn-piano v0.0.0");

        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        configParam(LEVEL_PARAM, -1.f, 1.f, 0.f, "Level", "dB", 0.f, 12.f, 0.f);

        configInput(PITCH_INPUT, "1V/octave pitch");
        configInput(GATE_INPUT, "Gate");
        configInput(VELOCITY_INPUT, "Velocity");
        configInput(PEDAL_INPUT, "Pedal");
        configInput(DEBUG_INPUT, "debug");

        configOutput(LEFT_OUTPUT, "±5V out");
        configOutput(RIGHT_OUTPUT, "±5V out");

        init();
    }

    sn_piano::~sn_piano() {}

    void sn_piano::init() {
        Shim *_shim = new Shim(Shim::settings(settings.preset, settings.options, settings.reverb, settings.resonance, settings.gain));

        _shim->setSampleRate(APP->engine->getSampleRate(), settings.resampling);
        _shim->setVelocityGamma(settings.velocity_gamma);

        float _pedal = inputs[PEDAL_INPUT].getVoltage();

        if (_pedal > 0.75f) {
            _shim->pedal(127);
        } else if (_pedal < 0.25f) {
            _shim->pedal(0);
        }

        {
            std::lock_guard<std::mutex> lock(guard);
            shim.reset(_shim);
        }
    }

    json_t *sn_piano::dataToJson() {
        json_t *root = json_object();

        switch (settings.resampling) {
        case INTERNAL:
            json_object_set_new(root, "resampling", json_string("internal"));
            break;

        case SPEEX:
            json_object_set_new(root, "resampling", json_string("speex"));
            break;
        }

        json_object_set_new(root, "velocity-gamma", json_real(settings.velocity_gamma));
        json_object_set_new(root, "no-reverb", json_boolean(!settings.reverb));

        try {
            json_t *p = preset::to_json(settings.preset);
            if (p) {
                json_object_set_new(root, "preset", p);
            }
        } catch (...) {
            WARN("sn-piano - error serialising preset");
        }

        try {
            json_t *o = piano::to_json(settings.options);
            if (o) {
                json_object_set_new(root, "options", o);
            }
        } catch (...) {
            WARN("sn-piano - error serialising options");
        }

        return root;
    }

    void sn_piano::dataFromJson(json_t *root) {
        json_t *resampling = json_object_get(root, "resampling");
        json_t *gamma = json_object_get(root, "velocity-gamma");
        json_t *no_reverb = json_object_get(root, "no-reverb");
        json_t *p = json_object_get(root, "preset");
        json_t *o = json_object_get(root, "options");

        if (resampling) {
            std::string s(json_string_value(resampling));

            if (s == "internal") {
                settings.resampling = INTERNAL;
            } else {
                settings.resampling = SPEEX;
            }
        }

        if (gamma) {
            float v = json_number_value(gamma);
            if (v >= GAMMA_MIN && v <= GAMMA_MAX) {
                settings.velocity_gamma = v;
            }
        }

        if (no_reverb) {
            bool v = json_boolean_value(no_reverb);
            settings.reverb = !v;
        }

        if (p) {
            auto _preset = preset::from_json(p);

            if (Shim::validate(_preset))
                settings.preset = _preset;
        }

        if (o) {
            auto _options = piano::from_json(o);

            if (Shim::validate(_options))
                settings.options = _options;
        }

        init();
    }

    void sn_piano::setResampling(RESAMPLE resampling) {
        switch (resampling) {
        case INTERNAL:
            settings.resampling = INTERNAL;
            break;

        case SPEEX:
            settings.resampling = SPEEX;
            break;
        }

        if (shim) {
            shim->setSampleRate(APP->engine->getSampleRate(), settings.resampling);
        }
    }

    void sn_piano::setVelocityGamma(double gamma) {
        if (gamma >= GAMMA_MIN && gamma <= GAMMA_MAX) {
            settings.velocity_gamma = gamma;

            if (shim) {
                shim->setVelocityGamma(settings.velocity_gamma);
            }
        }
    }

    void sn_piano::setReverb(const bool enabled) {
        settings.reverb = enabled;

        init();
    }

    void sn_piano::setResonance(const bool enabled) {
        settings.resonance = enabled;

        init();
    }

    void sn_piano::setGain(double gain) {
        if (gain >= GAIN_MIN && gain <= GAIN_MAX) {
            settings.gain = gain;

            init();
        }
    }

    void sn_piano::onSampleRateChange(const SampleRateChangeEvent &e) {
        if (shim) {
            shim->setSampleRate(e.sampleRate, settings.resampling);
        }
    }

    void sn_piano::process(const ProcessArgs &args) {
        std::shared_ptr<Shim> _shim;
        {
            std::lock_guard<std::mutex> lock(guard);
            _shim = shim;
        }

        auto start = std::chrono::steady_clock::now();

        float dB = 12.f * params[LEVEL_PARAM].getValue();
        float level = rack::dsp::dbToAmplitude(dB);
        int channels = inputs[PITCH_INPUT].getChannels();

        for (int ch = 0; ch < channels; ch++) {
            int8_t note = (int8_t)std::round(inputs[PITCH_INPUT].getPolyVoltage(ch) * 12.f + 60.f);
            int8_t velocity = (int8_t)std::round(inputs[VELOCITY_INPUT].getPolyVoltage(ch) * 127.f / 10.f);
            auto gateEvent = gate[ch].processEvent(inputs[GATE_INPUT].getPolyVoltage(ch));

            if (gateEvent == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
                notes[ch] = note;
                setVelocity(velocity, ch);
                setNoteGate(note, true, ch);
            }

            if (gateEvent == rack::dsp::SchmittTrigger::Event::UNTRIGGERED) {
                setVelocity(velocity, ch);
                setNoteGate(notes[ch], false, ch);
            }
        }

        auto pedalEvent = pedal.processEvent(inputs[PEDAL_INPUT].getVoltage());

        if (pedalEvent == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
            setCc(127, 64);
        }

        if (pedalEvent == rack::dsp::SchmittTrigger::Event::UNTRIGGERED) {
            setCc(0, 64);
        }

        if (outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected()) {
            float left = 0.f;
            float right = 0.f;

            if (_shim) {
                _shim->next(left, right);
            }

            outputs[LEFT_OUTPUT].setVoltage(level * left);
            outputs[RIGHT_OUTPUT].setVoltage(level * right);
        }

        if (_shim) {
            _shim->sweep();
        }

        // ... piano error?
        bool warning = _shim->warning(args.sampleRate);

        // ... overrun ?
        double µs = args.sampleTime * 1e6;
        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double, std::micro>(now - start).count();

        elapsed = elapsed * 0.825 + 0.175 * dt;

        bool overrun = static_cast<float>(elapsed / µs) > 5.f;

        lights[WARNING_LED].setBrightnessSmooth(warning || overrun ? 1.f : 0.f, args.sampleTime);

        // ... debug
        if (debug.processEvent(inputs[DEBUG_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
            INFO(">>>>> sn-piano:  dt:%f  elapsed:%f  %s %s", dt, elapsed, warning ? "SHIM" : "", overrun ? "OVERRUN" : "");
        }
    }

    void sn_piano::onMIDI(const midi::Message &message) {
        if (shim) {
            uint8_t status = message.getStatus();
            uint8_t channel = message.getChannel();
            uint8_t note = message.getNote();
            uint8_t value = message.getValue();

            if (status == 0x09) {
                shim->noteOn(note, value, channel);
            }

            if (status == 0x08) {
                shim->noteOff(note, channel);
            }

            if (status == 0x0b && note == 64) {
                shim->pedal(value);
            }
        }
    }

    sn_pianoWidget::sn_pianoWidget(sn_piano *module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/sn-piano.svg"), asset::plugin(pluginInstance, "res/sn-piano-dark.svg")));

        addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

        addParam(createParamCentered<RoundLargeBlackKnob>(SN_PIANO_PARAM_LEVEL, module, sn_piano::LEVEL_PARAM));

        addInput(createInputCentered<ThemedPJ301MPort>(SN_PIANO_INPUT_PITCH, module, sn_piano::PITCH_INPUT));
        addInput(createInputCentered<ThemedPJ301MPort>(SN_PIANO_INPUT_GATE, module, sn_piano::GATE_INPUT));
        addInput(createInputCentered<ThemedPJ301MPort>(SN_PIANO_INPUT_VELOCITY, module, sn_piano::VELOCITY_INPUT));
        addInput(createInputCentered<ThemedPJ301MPort>(SN_PIANO_INPUT_PEDAL, module, sn_piano::PEDAL_INPUT));
        addInput(createInputCentered<ThemedPJ301MPort>(SN_PIANO_INPUT_DEBUG, module, sn_piano::DEBUG_INPUT));

        addOutput(createOutputCentered<ThemedPJ301MPort>(SN_PIANO_OUTPUT_LEFT, module, sn_piano::LEFT_OUTPUT));
        addOutput(createOutputCentered<ThemedPJ301MPort>(SN_PIANO_OUTPUT_RIGHT, module, sn_piano::RIGHT_OUTPUT));

        addChild(createLightCentered<SmallLight<RedLight>>(SN_PIANO_LIGHT_WARNING, module, sn_piano::WARNING_LED));
    }

    void sn_pianoWidget::appendContextMenu(Menu *menu) {
        sn_piano *module = getModule<sn_piano>();

        if (module) {
            menu->addChild(new MenuSeparator);
            menu->addChild(createMenuLabel("sn-piano settings"));

            menu->addChild(createIndexSubmenuItem(
                "Resampling", {"Internal", "Speex"},
                [=]() {
                    switch (module->settings.resampling) {
                    case SPEEX:
                        return 1;

                    default:
                        return 0;
                    }
                },

                [=](int resampling) {
                    switch (resampling) {
                    case 0:
                        module->setResampling(INTERNAL);
                        break;

                    case 1:
                        module->setResampling(SPEEX);
                        break;
                    }
                }));

            menu->addChild(
                new VelocityGammaWidget(module->settings.velocity_gamma, [module](float gamma) { module->setVelocityGamma(gamma); }));

            menu->addChild(createCheckMenuItem(
                "Reverb", "", [=]() { return module->settings.reverb; }, [=]() { module->setReverb(!module->settings.reverb); }));

            menu->addChild(createCheckMenuItem(
                "Resonance", "", [=]() { return module->settings.resonance; },
                [=]() { module->setResonance(!module->settings.resonance); }));

            menu->addChild(new GainWidget(module->settings.gain, [module](float gain) { module->setGain(gain); }));
        }
    }
}; // namespace sn_piano

Model *model_sn_piano = createModel<sn_piano::sn_piano, sn_piano::sn_pianoWidget>("sn-piano");
