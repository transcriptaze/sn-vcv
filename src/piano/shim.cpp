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

    instrument::Settings Shim::settings(preset::Preset p) {
        instrument::Settings s;

        s.voicing = p.voicing;
        s.voice_options = piano_options();
        s.reverb = p.reverb;

        if (const char *value = std::getenv("GP_GAIN")) {
            s.gain *= preset::number(value);
        }

        return s;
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

    void read(const json_t *obj, const char *key, double &target) {
        if (json_is_object(obj)) {
            json_t *val = json_object_get(obj, key);
            if (json_is_number(val)) {
                target = json_number_value(val);
            }
        }
    }

    preset::Preset Shim::preset(json_t *object) {
        piano::Voicing voicing = piano::Voicing{};
        room::Options reverb = room::Options{};

        // voicing
        if (json_is_object(object)) {
            json_t *o = json_object_get(object, "voicing");

            if (json_is_object(o)) {
                // ... hammer voicing
                json_t *hammer = json_object_get(o, "hammer");

                if (json_is_object(hammer)) {
                    read(hammer, "stiffness_scale", voicing.hammer.stiffness_scale);
                    read(hammer, "mass_scale", voicing.hammer.mass_scale);
                    read(hammer, "felt_width_scale", voicing.hammer.felt_width_scale);
                    read(hammer, "maximum_velocity_mps", voicing.hammer.maximum_velocity_mps);
                    read(hammer, "velocity_exponent", voicing.hammer.velocity_exponent);
                }

                // ... strings voicing
                json_t *strings = json_object_get(o, "strings");

                if (json_is_object(strings)) {
                    read(strings, "decay_scale", voicing.strings.decay_scale);
                    read(strings, "partial_loss_scale", voicing.strings.partial_loss_scale);
                    read(strings, "inharmonicity_scale", voicing.strings.inharmonicity_scale);
                    read(strings, "unison_detune_scale", voicing.strings.unison_detune_scale);
                    read(strings, "fast_decay_scale", voicing.strings.fast_decay_scale);
                    read(strings, "horizontal_ratio", voicing.strings.horizontal_ratio);
                    read(strings, "longitudinal_gain", voicing.strings.longitudinal_gain);
                    read(strings, "bridge_coupling", voicing.strings.bridge_coupling);
                    read(strings, "treble_decay_scale", voicing.strings.treble_decay_scale);
                    read(strings, "treble_unison_detune", voicing.strings.treble_unison_detune);
                }

                // ... tone voicing
                json_t *tone = json_object_get(o, "tone");

                if (json_is_object(tone)) {
                    read(tone, "fundamental_boost_db", voicing.tone.fundamental_boost_db);
                    read(tone, "lower_overtone_cut_db", voicing.tone.lower_overtone_cut_db);
                    read(tone, "bridge_curve_scale", voicing.tone.bridge_curve_scale);
                    read(tone, "mid_gain_db", voicing.tone.mid_gain_db);
                    read(tone, "mid_frequency_hz", voicing.tone.mid_frequency_hz);
                    read(tone, "mid_width_octaves", voicing.tone.mid_width_octaves);
                }

                // ... soundboard voicing
                json_t *soundboard = json_object_get(o, "soundboard");

                if (json_is_object(soundboard)) {
                    read(soundboard, "bass_corner_hz", voicing.soundboard.bass_corner_hz);
                    read(soundboard, "treble_corner_hz", voicing.soundboard.treble_corner_hz);
                    read(soundboard, "treble_slope", voicing.soundboard.treble_slope);
                    read(soundboard, "decay_scale", voicing.soundboard.decay_scale);
                    read(soundboard, "ripple_fraction", voicing.soundboard.ripple_fraction);
                    read(soundboard, "low_mode_density", voicing.soundboard.low_mode_density);
                    read(soundboard, "spread", voicing.soundboard.spread);
                    read(soundboard, "position_depth", voicing.soundboard.position_depth);
                }

                // ... resonance
                json_t *resonance = json_object_get(o, "resonance");

                if (json_is_object(resonance)) {
                    read(resonance, "gain", voicing.resonance.gain);
                    read(resonance, "maximum_decay_seconds", voicing.resonance.maximum_decay_seconds);
                    read(resonance, "damper_decay_seconds", voicing.resonance.damper_decay_seconds);
                    read(resonance, "transition_seconds", voicing.resonance.transition_seconds);
                    read(resonance, "own_drive", voicing.resonance.own_drive);
                }
            }
        }

        // reverb
        if (json_is_object(object)) {
            json_t *o = json_object_get(object, "reverb");

            if (json_is_object(o)) {
                read(o, "mix", reverb.mix);
                read(o, "decay_seconds", reverb.decay_seconds);
                read(o, "predelay_ms", reverb.predelay_ms);
                read(o, "damping_hz", reverb.damping_hz);
            }
        }

        // 'k, done
        return preset::Preset{
            voicing,
            reverb,
        };
    }

    void write(json_t *obj, const char *key, const double &value) {
        json_t *val = json_real(value);

        if (val) {
            if (json_object_set_new(obj, key, val) != 0) {
                json_decref(val);
            }
        }
    }

    void attach(json_t *parent, const char *key, json_t *child) {
        if (json_object_set_new(parent, key, child) != 0) {
            json_decref(child);
        }
    }

    json_t *Shim::to_json(const preset::Preset &p) {
        json_t *root = json_object();
        if (!root) {
            return nullptr;
        }

        // voicing
        json_t *voicing = json_object();

        if (voicing) {
            // ... hammer voicing
            json_t *hammer = json_object();

            if (hammer) {
                write(hammer, "stiffness_scale", p.voicing.hammer.stiffness_scale);
                write(hammer, "mass_scale", p.voicing.hammer.mass_scale);
                write(hammer, "felt_width_scale", p.voicing.hammer.felt_width_scale);
                write(hammer, "maximum_velocity_mps", p.voicing.hammer.maximum_velocity_mps);
                write(hammer, "velocity_exponent", p.voicing.hammer.velocity_exponent);

                attach(voicing, "hammer", hammer);
            }

            // ... strings voicing
            json_t *strings = json_object();
            if (strings) {
                write(strings, "decay_scale", p.voicing.strings.decay_scale);
                write(strings, "partial_loss_scale", p.voicing.strings.partial_loss_scale);
                write(strings, "inharmonicity_scale", p.voicing.strings.inharmonicity_scale);
                write(strings, "unison_detune_scale", p.voicing.strings.unison_detune_scale);
                write(strings, "fast_decay_scale", p.voicing.strings.fast_decay_scale);
                write(strings, "horizontal_ratio", p.voicing.strings.horizontal_ratio);
                write(strings, "longitudinal_gain", p.voicing.strings.longitudinal_gain);
                write(strings, "bridge_coupling", p.voicing.strings.bridge_coupling);
                write(strings, "treble_decay_scale", p.voicing.strings.treble_decay_scale);
                write(strings, "treble_unison_detune", p.voicing.strings.treble_unison_detune);

                attach(voicing, "strings", strings);
            }

            // ... tone voicing
            json_t *tone = json_object();
            if (tone) {
                write(tone, "fundamental_boost_db", p.voicing.tone.fundamental_boost_db);
                write(tone, "lower_overtone_cut_db", p.voicing.tone.lower_overtone_cut_db);
                write(tone, "bridge_curve_scale", p.voicing.tone.bridge_curve_scale);
                write(tone, "mid_gain_db", p.voicing.tone.mid_gain_db);
                write(tone, "mid_frequency_hz", p.voicing.tone.mid_frequency_hz);
                write(tone, "mid_width_octaves", p.voicing.tone.mid_width_octaves);
                attach(voicing, "tone", tone);
            }

            // ... soundboard voicing
            json_t *soundboard = json_object();
            if (soundboard) {
                write(soundboard, "bass_corner_hz", p.voicing.soundboard.bass_corner_hz);
                write(soundboard, "treble_corner_hz", p.voicing.soundboard.treble_corner_hz);
                write(soundboard, "treble_slope", p.voicing.soundboard.treble_slope);
                write(soundboard, "decay_scale", p.voicing.soundboard.decay_scale);
                write(soundboard, "ripple_fraction", p.voicing.soundboard.ripple_fraction);
                write(soundboard, "low_mode_density", p.voicing.soundboard.low_mode_density);
                write(soundboard, "spread", p.voicing.soundboard.spread);
                write(soundboard, "position_depth", p.voicing.soundboard.position_depth);

                attach(voicing, "soundboard", soundboard);
            }

            // ... resonance
            json_t *resonance = json_object();
            if (resonance) {
                write(resonance, "gain", p.voicing.resonance.gain);
                write(resonance, "maximum_decay_seconds", p.voicing.resonance.maximum_decay_seconds);
                write(resonance, "damper_decay_seconds", p.voicing.resonance.damper_decay_seconds);
                write(resonance, "transition_seconds", p.voicing.resonance.transition_seconds);
                write(resonance, "own_drive", p.voicing.resonance.own_drive);
                attach(voicing, "resonance", resonance);
            }

            attach(root, "voicing", voicing);
        }

        // reverb
        json_t *reverb = json_object();

        if (reverb) {
            write(reverb, "mix", p.reverb.mix);
            write(reverb, "decay_seconds", p.reverb.decay_seconds);
            write(reverb, "predelay_ms", p.reverb.predelay_ms);
            write(reverb, "damping_hz", p.reverb.damping_hz);

            attach(root, "reverb", reverb);
        }

        return root;
    }

} // namespace sn_piano
