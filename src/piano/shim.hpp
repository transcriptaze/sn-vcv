#pragma once

#include <array>
#include <string>

#include "coopiano/instrument.hpp"
#include "coopiano/preset.hpp"
#include "coopiano/resampler.hpp"
#include "midi.hpp"

namespace sn_piano {
    constexpr int BLK = piano::BLOCK_SIZE;
    constexpr double GAMMA_MIN = 0.1;
    constexpr double GAMMA_MAX = 2.5;
    constexpr double GAIN_MIN = 0.5;
    constexpr double GAIN_MAX = 10.0;

    enum RESAMPLE {
        INTERNAL,
        SPEEX,
    };

    template <typename T, size_t capacity> struct FIFO {
        static_assert(capacity > 0, "capacity must be non-zero");

        std::array<T, capacity> queue{};
        size_t head = 0;
        size_t tail = 0;

        bool empty() const noexcept { return head == tail; }

        bool push(const T &item) noexcept {
            const size_t next = (head + 1) % capacity;

            if (next == tail) {
                return false; // full
            }

            queue[head] = item;
            head = next;
            return true;
        }

        bool pop(T &out) noexcept {
            if (empty()) {
                return false;
            }

            out = queue[tail];
            tail = (tail + 1) % capacity;

            return true;
        }
    };

    struct Command {
        enum Type { NOTE_ON, NOTE_OFF, PEDAL } type;

        int key = 0;
        int channel = 0;
        double position = 0; // pedal: 0 up .. 1 down
        int velocity = 0;
        uint64_t seed = 1;
        instrument::PreparedStrike *strike = nullptr;
    };

    struct Shim {
        using NextFn = void (Shim::*)(float &, float &);

        static instrument::Settings settings(preset::Preset p = preset::Preset{}, piano::Options options = piano::Options{},
                                             bool reverb = true, bool resonance = true, double gain = 1.0);

        static bool validate(const preset::Preset &p);
        static bool validate(const piano::Options &o);

        Shim(const instrument::Settings &s, float gamma = 1.f);
        ~Shim();

        void setSampleRate(const float fs, const RESAMPLE resampling);
        void setVelocityGamma(double gamma);

        void noteOn(uint8_t note, uint8_t velocity, uint8_t channel);
        void noteOff(uint8_t note, uint8_t channel);
        void pedal(uint8_t value);

        void next(float &left, float &right);
        void sweep();

        void process_internal(float &left, float &right);
        void process_speex(float &left, float &right);

        void enqueue(Command c);
        void render();
        void apply(const Command &c);
        bool warning(const float dt);

        instrument::Engine core;
        piano_host::detail::StereoResampler resampler;
        NextFn process = nullptr;
        double ok = 1.0;

        struct {
            struct {
                float left[160]; // 64 samples * 2 channels * (96kHz/44.1kHz)
                float right[160];
                float *p;
                float *q;
            } in;

            struct {
                float left[64];
                float right[64];
                float *p;
                float *q;
                size_t remaining = 0;
            } out;
        } internal;

        struct {
            dsp::SampleRateConverter<2> resampler;
            struct {
                float buffer[2 * BLK]; // left + right interleaved
                size_t head;
                size_t remaining = 0;
            } in;

            struct {
                float buffer[2560]; // 64 samples * 2 channels * (768kHz/44.1kHz)
                size_t head = 0;
                size_t remaining = 0;
            } out;
        } speex;

        double velocity_gamma = 1.0;
        uint64_t note_sequence = 1;

        struct {
            float left[BLK];
            float right[BLK];
            size_t remaining = 0;
        } buffer;

        FIFO<Command, 1024> commands;
        FIFO<instrument::PreparedStrike *, 1024> trash;
    };

} // namespace sn_piano