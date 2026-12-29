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

    instrument::Settings Shim::settings(preset::Preset p, bool no_reverb) {
        instrument::Settings s;
        room::Options reverb;

        s.voicing = p.voicing;
        s.voice_options = piano_options();

        reverb.mix = no_reverb ? 0.0 : p.reverb.mix;
        reverb.decay_seconds = p.reverb.decay_seconds;
        reverb.predelay_ms = p.reverb.predelay_ms;
        reverb.damping_hz = p.reverb.damping_hz;

        s.reverb = reverb;

        if (const char *value = std::getenv("GP_GAIN")) {
            s.gain *= preset::number(value);
        }

        return s;
    }

    bool Shim::validate(const preset::Preset &p) {
        try {
            preset::validate(p);

            return true;

        } catch (...) {
            WARN("sn-piano - invalid preset");
        }

        return false;
    }

    // NTS: instrument::Engine::latency_samples() is 0
    Shim::Shim(const instrument::Settings &settings, float gamma)
        : core(settings), resampler(48000, BLK, instrument::Engine::latency_samples()) {
        if (gamma >= GAMMA_MIN && gamma <= GAMMA_MAX) {
            velocity_gamma = gamma;
        }

        internal.in.p = buffer.left;
        internal.in.q = buffer.right;
        internal.out.p = internal.out.left;
        internal.out.q = internal.out.right;

        speex.resampler.setChannels(2);
        speex.resampler.setQuality(10);
        speex.resampler.setRates(piano::FS, 48000);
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

    void Shim::setSampleRate(const float fs, const RESAMPLE resampling) {
        if (resampling == INTERNAL && piano_host::supported_rate(fs)) {
            INFO("sn-piano::shim resample (%.1fkHz, %s)", fs / 1000.0, "internal");
            resampler = piano_host::detail::StereoResampler(static_cast<unsigned>(fs), BLK, instrument::Engine::latency_samples());
            process = &Shim::process_internal;
        } else {
            INFO("sn-piano::shim resample (%.1fkHz, %s)", fs / 1000.0, "speex");
            speex.resampler.setRates(piano::FS, fs);
            process = &Shim::process_speex;
        }
    }

    void Shim::setVelocityGamma(float gamma) {
        if (gamma >= GAMMA_MIN && gamma <= GAMMA_MAX) {
            velocity_gamma = gamma;
        }
    }

    void Shim::noteOn(uint8_t note, uint8_t velocity, uint8_t channel) {
        double vel = maths::clamp(std::pow(velocity / 127.0, velocity_gamma), 0.02, 1.0);
        uint64_t seed = 0x9e3779b97f4a7c15ULL ^ (note_sequence++ * 0x100000001b3ULL) ^ ((uint64_t)note << 32);

        Command c;

        c.type = Command::NOTE_ON;
        c.channel = channel;
        c.key = note;
        c.strike = new instrument::PreparedStrike(core.prepare(note, vel, seed));

        enqueue(c);
    }

    void Shim::noteOff(uint8_t note, uint8_t channel) {
        Command c;

        c.type = Command::NOTE_OFF;
        c.channel = channel;
        c.key = note;

        enqueue(c);
    }

    void Shim::pedal(uint8_t value) {
        Command c;

        c.type = Command::PEDAL;
        c.channel = 0;
        c.position = (double)value / 127.0;

        enqueue(c);
    }

    // NTS: silently discards commands if command buffer is full
    void Shim::enqueue(Command c) {
        if (!commands.push(c)) {
            WARN("sn-piano::overflow");
            ok = 0.0;

            // ... clean up
            if (c.type == Command::NOTE_ON) {
                delete c.strike;
            }

            core.reset();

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
    }

    void Shim::next(float &left, float &right) {
        if (process) {
            (this->*process)(left, right);
            return;
        }

        // ... default
        left = 0.f;
        right = 0.f;
    }

    void Shim::process_internal(float &left, float &right) {
        if (internal.out.remaining == 0) {
            size_t N = resampler.input_needed(64);

            for (size_t i = 0; i < N; i++) {
                if (buffer.remaining == 0) {
                    render();

                    internal.in.p = buffer.left;
                    internal.in.q = buffer.right;

                    if (buffer.remaining == 0) {
                        DEBUG("sn-piano::underflow");
                        ok = 0.0;
                        left = 0.f;
                        right = 0.f;
                        return;
                    }
                }

                internal.in.left[i] = *internal.in.p++;
                internal.in.right[i] = *internal.in.q++;

                buffer.remaining--;
            }

            resampler.process(internal.in.left, internal.in.right, N, internal.out.left, internal.out.right, 64);
            internal.out.p = internal.out.left;
            internal.out.q = internal.out.right;
            internal.out.remaining = 64;
        }

        if (internal.out.remaining > 0) {
            left = 6.0f * (*internal.out.p++);
            right = 6.0f * (*internal.out.q++);

            internal.out.remaining--;
        } else {
            left = 0.f;
            right = 0.f;
        }
    }

    void Shim::process_speex(float &left, float &right) {
        if (speex.out.remaining == 0) {
            if (speex.in.remaining == 0) {
                render();

                if (buffer.remaining == 0) {
                    DEBUG("sn-piano::underflow");
                    ok = 0.0;
                    left = 0.f;
                    right = 0.f;
                    return;
                }

                int j = 0;
                int k = 0;
                int l = 0;
                for (std::size_t i = 0; i < BLK; ++i) {
                    speex.in.buffer[j++] = buffer.left[k++];
                    speex.in.buffer[j++] = buffer.right[l++];
                }

                speex.in.head = 0;
                speex.in.remaining = buffer.remaining;

                buffer.remaining = 0;
            }

            int N = 16;
            int M = speex.in.remaining;

            speex.resampler.process(&speex.in.buffer[speex.in.head], 2, &M, speex.out.buffer, 2, &N);

            speex.in.remaining -= M;
            speex.in.head += 2 * M;
            speex.out.head = 0;
            speex.out.remaining += N;
        }

        if (speex.out.remaining > 0) {
            left = 6.0f * speex.out.buffer[speex.out.head++];
            right = 6.0f * speex.out.buffer[speex.out.head++];

            speex.out.remaining--;
        } else {
            left = 0.f;
            right = 0.f;
        }
    }

    void Shim::sweep() {
        instrument::PreparedStrike *strike;
        while (trash.pop(strike)) {
            delete strike;
        }
    }

    bool Shim::warning(float fs) {
        constexpr double FS = 44100.0;
        constexpr double T = 0.0001;

        if (ok < 0.99) {
            const double t = T * fs / FS;

            ok += t * (1.0 - ok);

            return true;
        }

        return false;
    }

    void Shim::debug() { ok = 0.f; }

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
