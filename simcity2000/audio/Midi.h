#pragma once
#include <cstdint>
#include <vector>

namespace sc2k::audio {
constexpr unsigned Rate=44100;
struct Event {
    std::uint64_t frame;
    std::uint32_t message;
};
struct Score {
    std::vector<Event> events;
    std::uint64_t frames=0;
};
// Standard MIDI files with a metrical time division, formats 0 and 1.
Score ParseMidi(const std::vector<std::uint8_t>& bytes);
}
