#pragma once

#include <array>
#include <string>

// #include "buffer.hpp"
#include "midi.hpp"
// #include "piano.hpp"

// #include "../coopiano/instrument.hpp"

namespace sn_piano {
    constexpr int BLK = 256;
    // constexpr int BLK = piano::BLOCK_SIZE;

    // void configure_voicing(const std::string &path);
    // instrument::Settings instrument_settings();

    struct Command {
        enum Type { NOTE_ON, NOTE_OFF, PEDAL } type;

        int key = 0;
        int channel = 0;
        double position = 0; // pedal: 0 up .. 1 down
        int velocity = 0;
        uint64_t seed = 1;
        // instrument::PreparedStrike *strike = nullptr;
    };

    struct Shim {
        Shim();
        // Shim(const instrument::Settings &settings);
        ~Shim();

        void initialise();

        void noteOn(Note note);
        void noteOff(Note note);

        void next(float &left, float &right);
        void sweep();

        void enqueue(Command c);
        void render();
        void apply(const Command &c);

        // AudioBuffer buffer;
        // instrument::Engine core;

        double velocity_gamma = 1;
        uint64_t note_sequence = 1;

        struct {
            float left[BLK];
            float right[BLK];
            size_t head = 0;
            size_t tail = 0;
        } fifo;

        struct {
            std::array<Command, 1024> queue;
            size_t head = 0;
            size_t tail = 0;
        } commands;

        // struct {
        //     std::array<instrument::PreparedStrike *, 1024> queue;
        //     size_t head = 0;
        //     size_t tail = 0;
        // } trash;
    };

} // namespace sn_piano