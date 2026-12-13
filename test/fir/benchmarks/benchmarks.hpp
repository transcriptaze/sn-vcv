#pragma once

constexpr double FS = 48000.0; // 48kHz
constexpr double FS4 = 4 * FS;
constexpr uint64_t SAMPLES = FS * 60 * 5;
