#include <algorithm>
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
const auto SN_PIANO_INPUT_DEBUG = mm2px(Vec(7.33, 101.32));
const auto SN_PIANO_OUTPUT_LEFT = mm2px(Vec(7.33, 114.34));
const auto SN_PIANO_OUTPUT_RIGHT = mm2px(Vec(18.07, 114.34));
const auto SN_PIANO_PARAM_LEVEL = mm2px(Vec(12.7, 81.8));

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

        // ... initialise piano
        // configure_voicing("");
        //
        // engine = new Engine(instrument_settings());
        // std::optional<Shim> shim{std::in_place};
        // shim.emplace(newCfg);
    }

    sn_piano::~sn_piano() {}

    json_t *sn_piano::dataToJson() {
        json_t *root = json_object();

        return root;
    }

    void sn_piano::dataFromJson(json_t *root) {
        // const auto &options = piano_options();
        // if (!std::isfinite(options.damper_scale) || options.damper_scale <= 0 || !std::isfinite(options.knock_gain) ||
        //     options.knock_gain < 0) {
        //     throw std::invalid_argument("GP_DAMP_SCALE must be positive and GP_KNOCK_GAIN nonnegative; both finite");
        // }
    }

    void sn_piano::onSampleRateChange(const SampleRateChangeEvent &e) { shim.setSampleRate(e.sampleRate); }

    void sn_piano::process(const ProcessArgs &args) {
        float dB = 12.f * params[LEVEL_PARAM].getValue();
        float level = rack::dsp::dbToAmplitude(dB);

        int8_t note = (int8_t)std::round(inputs[PITCH_INPUT].getVoltage() * 12.f + 60.f);
        int8_t velocity = (int8_t)std::round(inputs[VELOCITY_INPUT].getVoltage() * 127.f / 10.f);
        auto gateEvent = gate.processEvent(inputs[GATE_INPUT].getVoltage());
        auto pedalEvent = pedal.processEvent(inputs[PEDAL_INPUT].getVoltage());

        if (gateEvent == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
            setVelocity(velocity, 0);
            setNoteGate(note, true, 0);
        }

        if (gateEvent == rack::dsp::SchmittTrigger::Event::UNTRIGGERED) {
            setVelocity(velocity, 0);
            setNoteGate(note, false, 0);
        }

        if (pedalEvent == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
            INFO(">>>>> sn-piano::pedal ON");
            setCc(127, 64);
        }

        if (pedalEvent == rack::dsp::SchmittTrigger::Event::UNTRIGGERED) {
            INFO(">>>>> sn-piano::pedal OFF");
            setCc(0, 64);
        }

        if (outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected()) {
            float left;
            float right;

            shim.next(left, right);

            outputs[LEFT_OUTPUT].setVoltage(level * left);
            outputs[RIGHT_OUTPUT].setVoltage(level * right);
        }

        shim.sweep();

        if (debug.processEvent(inputs[DEBUG_INPUT].getVoltage()) == rack::dsp::SchmittTrigger::Event::TRIGGERED) {
            shim.debug();
        }
    }

    void sn_piano::onMIDI(const midi::Message &message) {
        int size = message.getSize();
        int64_t frame = message.getFrame();
        uint8_t status = message.getStatus();
        uint8_t note = message.getNote();
        uint8_t velocity = message.getValue();

        INFO(">>>>>>> sn-piano::MIDI::onMessage  msg:%s  frame:%lld  size:%d  status:%02x  note:%d  velocity:%d",
             message.toString().c_str(), frame, size, status, note, velocity);

        if (status == 0x09) {
            shim.noteOn(note, velocity);
        }

        if (status == 0x08) {
            shim.noteOff(note);
        }

        if (status == 0x0b && note == 64) {
            shim.pedal(velocity);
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
    }

    void sn_pianoWidget::appendContextMenu(Menu *menu) {
        // sn_piano *module = getModule<sn_piano>();

        menu->addChild(new MenuSeparator);
        menu->addChild(createMenuLabel("sn-piano settings"));
    }
}; // namespace sn_piano

Model *model_sn_piano = createModel<sn_piano::sn_piano, sn_piano::sn_pianoWidget>("sn-piano");
