#pragma once

// Host-side preset I/O. The synthesis library remains independent of files.
#include "piano.hpp"
#include "reverb.hpp"
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace preset {
    // The host splits instrument settings from room effects. Only voicing crosses
    // the piano.hpp API boundary; room settings never enter the synthesis library.
    struct Preset {
        piano::Voicing voicing;
        room::Options reverb;
    };

    inline void validate(const Preset &p) {
        piano::validate_voicing(p.voicing);
        room::validate_options(p.reverb);
    }

    struct Setting {
        const char *section;
        const char *name;
        double *value;
        const char *description;
    };

    inline std::vector<Setting> settings(piano::Voicing &v) {
        return {
            {"hammer", "stiffness_scale", &v.hammer.stiffness_scale, "Felt stiffness curve multiplier [0.25,4]."},
            {"hammer", "mass_scale", &v.hammer.mass_scale, "Hammer mass curve multiplier [0.5,2]."},
            {"hammer", "felt_width_scale", &v.hammer.felt_width_scale, "Contact width curve multiplier [0.5,2]."},
            {"hammer", "maximum_velocity_mps", &v.hammer.maximum_velocity_mps, "Hammer speed at velocity 1, metres/second [2,8]."},
            {"hammer", "velocity_exponent", &v.hammer.velocity_exponent, "Speed = maximum_velocity_mps * velocity^exponent [0.75,2.5]."},
            {"strings", "decay_scale", &v.strings.decay_scale, "Late fundamental T60 curve multiplier [0.25,2]."},
            {"strings", "treble_decay_scale", &v.strings.treble_decay_scale,
             "Natural treble decay multiplier [0.1,2]; blends from C6 to F#6, full above."},
            {"strings", "treble_unison_detune", &v.strings.treble_unison_detune,
             "Minimum unison detune [0,3]; blends from G5 to C6, full above; 0.875 puts the outer strings about 1.6 cents apart."},
            {"strings", "partial_loss_scale", &v.strings.partial_loss_scale, "Quadratic frequency-dependent loss multiplier [0.25,4]."},
            {"strings", "inharmonicity_scale", &v.strings.inharmonicity_scale, "String stiffness/inharmonicity curve multiplier [0,3]."},
            {"strings", "unison_detune_scale", &v.strings.unison_detune_scale, "Unison detuning curve multiplier [0,3]."},
            {"strings", "fast_decay_scale", &v.strings.fast_decay_scale,
             "Fast/slow decay-ratio curve multiplier [0.75,2], resulting ratio >=1."},
            {"strings", "horizontal_ratio", &v.strings.horizontal_ratio, "Slow/fast polarization amplitude ratio [0,1]."},
            {"strings", "longitudinal_gain", &v.strings.longitudinal_gain, "Quadratic longitudinal excitation gain, per newton [0,0.5]."},
            {"strings", "bridge_coupling", &v.strings.bridge_coupling,
             "String-soundboard admittance coupling: per-partial decay and detuning [0,3]."},
            {"tone", "fundamental_boost_db", &v.tone.fundamental_boost_db,
             "Output boost in dB [-6,12], strongest A2-A3 and tapered to zero A1/A4."},
            {"tone", "lower_overtone_cut_db", &v.tone.lower_overtone_cut_db,
             "Output cut in dB [0,12], same register taper, overtones around 220-1000 Hz."},
            {"tone", "bridge_curve_scale", &v.tone.bridge_curve_scale,
             "Existing bridge EQ depth multiplier [0,2]; register taper retained."},
            {"tone", "mid_gain_db", &v.tone.mid_gain_db, "Additional bell-shaped bridge EQ in dB [-9,9], across all keys."},
            {"tone", "mid_frequency_hz", &v.tone.mid_frequency_hz, "Bell centre in Hz [200,5000]."},
            {"tone", "mid_width_octaves", &v.tone.mid_width_octaves, "Gaussian bell standard deviation in octaves [0.2,2]."},
            {"soundboard", "bass_corner_hz", &v.soundboard.bass_corner_hz,
             "Bass radiation corner in Hz [30,250]; lower retains more bass."},
            {"soundboard", "treble_corner_hz", &v.soundboard.treble_corner_hz, "Treble radiation corner in Hz [1500,10000]."},
            {"soundboard", "treble_slope", &v.soundboard.treble_slope, "Treble rolloff exponent [0.5,3]."},
            {"soundboard", "decay_scale", &v.soundboard.decay_scale, "Board modal decay and impulse length multiplier [0.25,2]."},
            {"soundboard", "low_mode_density", &v.soundboard.low_mode_density,
             "Low board mode spacing [0,1]: 0 sparse, 1 dense; intermediate values rebuild the modal layout."},
            {"soundboard", "ripple_fraction", &v.soundboard.ripple_fraction, "Fraction of narrow modal ripple retained [0,1]."},
            {"soundboard", "spread", &v.soundboard.spread, "Stereo spread of bridge regions [0,1]; 0 centres everything."},
            {"soundboard", "position_depth", &v.soundboard.position_depth,
             "How much a region's bridge position colours the board [0,1]; 0 keeps one shared response."},
            {"resonance", "gain", &v.resonance.gain, "Sympathetic coupling gain [0,1]; zero bypasses the bank."},
            {"resonance", "maximum_decay_seconds", &v.resonance.maximum_decay_seconds, "Open sympathetic T60 cap in seconds [1,30]."},
            {"resonance", "damper_decay_seconds", &v.resonance.damper_decay_seconds, "Closed sympathetic T60 in seconds [0.03,2]."},
            {"resonance", "transition_seconds", &v.resonance.transition_seconds, "Sympathetic damper transition in seconds [0.001,0.2]."},
            {"resonance", "own_drive", &v.resonance.own_drive,
             "Share of a key's own force driving its own resonators [0,1]; 0 avoids a nominal-pitch copy beating against the unisons."},
        };
    }

    inline std::vector<Setting> settings(Preset &p) {
        auto fields = settings(p.voicing);
        fields.insert(
            fields.end(),
            {
                {"reverb", "mix", &p.reverb.mix, "Wet level relative to unchanged dry audio [0,1]; zero is exact bypass."},
                {"reverb", "decay_seconds", &p.reverb.decay_seconds, "Nominal low-frequency room T60 in seconds [0.2,4]."},
                {"reverb", "predelay_ms", &p.reverb.predelay_ms, "Delay before the room response, milliseconds [0,80]."},
                {"reverb", "damping_hz", &p.reverb.damping_hz, "Feedback lowpass cutoff in Hz [500,12000]; lower gives darker tails."},
            });

        return fields;
    }

    inline double number(const std::string &s) {
        size_t used = 0;
        double value = std::stod(s, &used);
        if (used != s.size() || !std::isfinite(value)) {
            throw std::invalid_argument("expected a finite number, got '" + s + "'");
        }

        return value;
    }

    inline void read(const json_t *obj, const char *key, double &target) {
        if (json_is_object(obj)) {
            json_t *val = json_object_get(obj, key);
            if (json_is_number(val)) {
                target = json_number_value(val);
            }
        }
    }

    inline preset::Preset from_json(json_t *object) {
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

    inline void write(json_t *obj, const char *key, const double &value) {
        json_t *val = json_real(value);

        if (val) {
            if (json_object_set_new(obj, key, val) != 0) {
                json_decref(val);
            }
        }
    }

    inline void attach(json_t *parent, const char *key, json_t *child) {
        if (json_object_set_new(parent, key, child) != 0) {
            json_decref(child);
        }
    }

    inline json_t *to_json(const preset::Preset &p) {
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

} // namespace preset
