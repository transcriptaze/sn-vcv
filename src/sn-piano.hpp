#include "plugin.hpp"

#include <rack.hpp>

#include "piano/shim.hpp"

namespace sn_piano {
    struct sn_piano : rack::Module {
        enum ParamId { PARAMS_LEN };

        enum InputId {
            C4_INPUT,
            DEBUG_INPUT,
            INPUTS_LEN,
        };

        enum OutputId { LEFT_OUTPUT, RIGHT_OUTPUT, OUTPUTS_LEN };

        enum LightId { LIGHTS_LEN };

        sn_piano();
        virtual ~sn_piano();

        json_t *dataToJson() override;
        void dataFromJson(json_t *) override;
        void onSampleRateChange(const SampleRateChangeEvent &e) override;
        void process(const ProcessArgs &args) override;

        bool noteOn = false;
        dsp::SchmittTrigger C4;
        dsp::SchmittTrigger debug;

        Shim shim;
    };

    struct sn_pianoWidget : rack::ModuleWidget {
        sn_pianoWidget(sn_piano *);

        void appendContextMenu(rack::Menu *) override;
    };
}; // namespace sn_piano
