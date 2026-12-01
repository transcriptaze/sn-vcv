#include "../plugin.hpp"

// #include "../coopiano/preset.hpp"
#include "shim.hpp"

namespace sn_piano {
    // piano::Voicing host_voicing;
    // room::Options host_reverb;

    // void configure_voicing(const std::string &path) {
    //     // auto candidate = path.empty() ? preset::Preset{} : preset::load(path);
// 
    //     auto candidate = preset::Preset{};
// 
    //     if (const char *value = std::getenv("GP_RESONANCE_GAIN")) {
    //         candidate.voicing.resonance.gain = preset::number(value);
    //     }
// 
    //     if (std::getenv("GP_NO_RESONANCE")) {
    //         candidate.voicing.resonance.gain = 0.0;
    //     }
// 
    //     if (const char *value = std::getenv("GP_REVERB_MIX")) {
    //         candidate.reverb.mix = preset::number(value);
    //     }
// 
    //     if (std::getenv("GP_NO_REVERB")) {
    //         candidate.reverb.mix = 0.0;
    //     }
// 
    //     // preset::validate(candidate);
// 
    //     host_voicing = candidate.voicing;
    //     host_reverb = candidate.reverb;
    // }

    // const piano::Options &piano_options() {
    //     static const piano::Options options = [] {
    //         piano::Options o;
// 
    //         if (const char *value = std::getenv("GP_DAMP_SCALE")) {
    //             o.damper_scale = preset::number(value);
    //         }
// 
    //         if (const char *value = std::getenv("GP_KNOCK_GAIN")) {
    //             o.knock_gain = preset::number(value);
    //         }
// 
    //         o.knock = !std::getenv("GP_NO_KNOCK");
    //         o.scrape = !std::getenv("GP_NO_SCRAPE");
    //         o.damper_noise = !std::getenv("GP_NO_DAMPNOISE");
// 
    //         if (const char *value = std::getenv("GP_SOFT_LONGITUDINAL")) {
    //             std::string flag(value);
    //             if (flag != "0" && flag != "1") {
    //                 throw std::invalid_argument("GP_SOFT_LONGITUDINAL must be 0 or 1");
    //             }
// 
    //             o.soften_longitudinal_highs = flag == "1";
    //         }
// 
    //         return o;
    //     }();
// 
    //     return options;
    // }

    // instrument::Settings instrument_settings() {
    //     instrument::Settings s;
// 
    //     s.voicing = host_voicing;
    //     s.voice_options = piano_options();
    //     s.reverb = host_reverb;
// 
    //     if (const char *value = std::getenv("GP_GAIN")) {
    //         s.gain *= preset::number(value);
    //     }
// 
    //     return s;
    // }

    Shim::Shim(const instrument::Settings &settings) : core(settings) {
        if (const char *value = std::getenv("GP_VEL_GAMMA")) {
            velocity_gamma = preset::number(value);
        }

        if (!std::isfinite(velocity_gamma) || velocity_gamma <= 0) {
            throw std::invalid_argument("GP_VEL_GAMMA must be finite and positive");
        }
    }

    Shim::~Shim() {
        while (commands.tail != commands.head) {
            Command c = commands.queue[commands.tail];

            commands.tail = (commands.tail + 1) % 1024;

            if (c.type == Command::NOTE_ON) {
                delete c.strike;
            }
        }

        // Command c;
        // while (cmds.pop(c)) {
        //     if (c.type == Command::NOTE_ON) {
        //         delete c.strike;
        //     }
        // }

        // instrument::PreparedStrike *strike;
        // while (trash.pop(strike)) {
        //     delete strike;
        // }
    }

    void Shim::initialise() { piano.initialise(); }

    void Shim::noteOn(sn_midi::Note note) {
        int channel = 0;   // MIDI channel
        int key = 60;      // MIDI note
        int velocity = 80; // MIDI velociy [0..127]
        uint64_t seed = 0x9e3779b97f4a7c15ULL ^ (note_sequence++ * 0x100000001b3ULL) ^ ((uint64_t)key << 32);

        Command c;

        c.channel = channel;
        c.key = key;
        c.type = Command::NOTE_ON;
        c.strike = new instrument::PreparedStrike(core.prepare(key, velocity, seed));

        enqueue(c);
    }

    void Shim::noteOff(sn_midi::Note note) {
        int channel = 0; // MIDI channel
        int key = 60;    // MIDI note

        Command c;

        c.channel = channel;
        c.key = key;
        c.type = Command::NOTE_OFF;
        enqueue(c);
    }

    // NTS: silently discards commands if command buffer is full
    void Shim::enqueue(Command c) {
        size_t head = commands.head;
        size_t next = (head + 1) % 1024;

        if (next != commands.tail) {
            commands.queue[head] = c;
            commands.head = next;
        } else {
            WARN(">>>> ERROR  sn-piano::overflow");
            if (c.type == Command::NOTE_ON) {
                delete c.strike;
            }

            // ... ooops!!
            // core.reset();
            // drain command queue
            // clear trash
            // etc
        }
    }

    void Shim::next(float &left, float &right) {
        if (fifo.tail == fifo.head) {
            render();
        }

        left = fifo.left[fifo.tail];
        right = fifo.right[fifo.tail];

        fifo.tail++;
    }

    void Shim::sweep() {
        size_t next = trash.tail;

        while (next != trash.head) {
            instrument::PreparedStrike *strike = trash.queue[next];

            next = (next + 1) % 1024;

            delete strike;
        }

        trash.tail = next;
    }

    void Shim::render() {
        size_t next = commands.tail;

        while (next != commands.head) {
            Command c = commands.queue[next];

            next = (next + 1) % 1024;

            apply(c);

            if (c.type == Command::NOTE_ON) {
                size_t head = trash.head;
                size_t next = (head + 1) % 1024;

                if (next != trash.tail) {
                    trash.queue[head] = c.strike;
                    trash.head = next;
                }
            }
        }

        commands.tail = next;

        core.render_block(fifo.left, fifo.right);
        fifo.tail = 0;
        fifo.head = BLK;
    }

    void Shim::apply(const Command &c) {
        switch (c.type) {
        case Command::NOTE_ON:
            if (c.strike) {
                core.start(*c.strike, c.channel);
            }
            break;

        case Command::NOTE_OFF:
            core.note_off(c.key, c.channel);
            break;

        case Command::PEDAL:
            core.pedal(c.channel, c.position);
            break;

        default:
            INFO(">>> sn-piano::apply  OOOPS");
        }
    }

} // namespace sn_piano
