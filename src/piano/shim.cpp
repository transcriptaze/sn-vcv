#include "../plugin.hpp"

#include "coopiano/preset.hpp"
#include "shim.hpp"

namespace sn_piano {
    // piano::Voicing host_voicing;
    // room::Options host_reverb;
    //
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

    const piano::Options &piano_options() {
        static const piano::Options options = [] {
            piano::Options o;

            if (const char *value = std::getenv("GP_DAMP_SCALE")) {
                o.damper_scale = preset::number(value);
            }

            if (const char *value = std::getenv("GP_KNOCK_GAIN")) {
                o.knock_gain = preset::number(value);
            }

            o.knock = !std::getenv("GP_NO_KNOCK");
            o.scrape = !std::getenv("GP_NO_SCRAPE");
            o.damper_noise = !std::getenv("GP_NO_DAMPNOISE");

            if (const char *value = std::getenv("GP_SOFT_LONGITUDINAL")) {
                std::string flag(value);
                if (flag != "0" && flag != "1") {
                    throw std::invalid_argument("GP_SOFT_LONGITUDINAL must be 0 or 1");
                }

                o.soften_longitudinal_highs = flag == "1";
            }

            return o;
        }();

        return options;
    }

    instrument::Settings instrument_settings() {
        instrument::Settings s;

        // s.voicing = host_voicing;
        // s.voice_options = piano_options();
        // s.reverb = host_reverb;

        auto candidate = preset::Preset{};
        s.voicing = candidate.voicing;
        s.voice_options = piano_options();
        s.reverb = candidate.reverb;

        if (const char *value = std::getenv("GP_GAIN")) {
            s.gain *= preset::number(value);
        }

        return s;
    }

    Shim::Shim(const instrument::Settings &settings) : core(settings), resampler(piano::FS, BLK, instrument::Engine::latency_samples()) {
        if (const char *value = std::getenv("GP_VEL_GAMMA")) {
            velocity_gamma = preset::number(value);
        }

        if (!std::isfinite(velocity_gamma) || velocity_gamma <= 0) {
            throw std::invalid_argument("GP_VEL_GAMMA must be finite and positive");
        }
    }

    Shim::~Shim() {
        Command c;
        while (commands.pop(c)) {
            if (c.type == Command::NOTE_ON) {
                delete c.strike;
            }
        }

        instrument::PreparedStrike *strike;
        while (trash.pop(strike)) {
            delete strike;
        }
    }

    void Shim::setSampleRate(const float fs) {
        INFO("sn-piano::shim sample rate changed (%f)", fs);
        resampler = piano_host::detail::StereoResampler(static_cast<unsigned>(fs), BLK, instrument::Engine::latency_samples());
    }

    void Shim::noteOn(uint8_t note, uint8_t velocity) {
        int channel = 0;
        double vel = maths::clamp(std::pow(velocity / 127.0, velocity_gamma), 0.02, 1.0);
        uint64_t seed = 0x9e3779b97f4a7c15ULL ^ (note_sequence++ * 0x100000001b3ULL) ^ ((uint64_t)note << 32);

        INFO(">>>> sn-piano::shim::noteOn  note:%d velocity:%d  vel:%.f", note, velocity, vel);

        Command c;

        c.type = Command::NOTE_ON;
        c.channel = channel;
        c.key = note;
        c.strike = new instrument::PreparedStrike(core.prepare(note, vel, seed));

        enqueue(c);
    }

    void Shim::noteOff(uint8_t note) {
        int channel = 0;

        INFO(">>>> sn-piano::shim::noteOff  note:%d", note);

        Command c;

        c.type = Command::NOTE_OFF;
        c.channel = channel;
        c.key = note;

        enqueue(c);
    }

    void Shim::pedal(uint8_t value) {
        int channel = 0;

        INFO(">>>> sn-piano::shim::pedal  value:%d", value);

        Command c;

        c.type = Command::PEDAL;
        c.channel = channel;
        c.position = (double)value / 127.0;

        enqueue(c);
    }

    // NTS: silently discards commands if command buffer is full
    void Shim::enqueue(Command c) {
        if (!commands.push(c)) {
            // FIXME set status LED
            WARN(">>>> ERROR  sn-piano::overflow");
            if (c.type == Command::NOTE_ON) {
                delete c.strike;
            }

            // FIXME
            // core.reset();
            // drain command queue
            // clear trash
            // etc
        }
    }

    void Shim::next(float &left, float &right) {
        size_t N = resampler.input_needed(1);
        float l[N];
        float r[N];

        for (size_t i = 0; i < N; i++) {
            if (buffer.remaining == 0) {
                render();

                if (buffer.remaining == 0) {
                    left = 0.f;
                    right = 0.f;
                    return;
                }
            }

            int ix = BLK - buffer.remaining;
            l[i] = buffer.left[ix];
            r[i] = buffer.right[ix];

            buffer.remaining--;
        }

        float ll[1];
        float rr[1];
        resampler.process(l, r, N, ll, rr, 1);

        left = 6.0f * ll[0];
        right = 6.0f * rr[0];
    }

    void Shim::sweep() {
        instrument::PreparedStrike *strike;
        while (trash.pop(strike)) {
            delete strike;
        }
    }

    void Shim::debug() {
        constexpr uint64_t limit = uint64_t(std::numeric_limits<int64_t>::max()) / piano::FS - 2;
        size_t start = resampler.output_position();
        size_t count = 1;
        size_t t = (limit - start) / piano::FS;

        if (start > limit - count) {
            WARN(">>>>> sn-piano::shim AWOOOOGAHHH");
        } else {
            WARN(">>>>> sn-piano::shim limit:%llu  start:%zu  count:%zu  margin:%llu  t:%zu years", limit, start, count, limit - count,
                 t / (60 * 60 * 24 * 365));
        }
    }

    void Shim::render() {
        Command c;
        while (commands.pop(c)) {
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

        core.render_block(buffer.left, buffer.right);
        buffer.remaining = BLK;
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
        }
    }

} // namespace sn_piano
