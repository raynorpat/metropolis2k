#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace sc2k::sim { class SimulationSession; }

namespace sc2k::ui {
struct StatusSnapshot
{
    unsigned year = 0, month = 12; // No valid month when the workspace is empty.
    std::uint32_t population = 0;
    std::int32_t funds = 0;
    std::array<std::int16_t,3> demand{};
    bool paused = false;

    static StatusSnapshot Read(const sim::SimulationSession* session);
    std::string Date() const;
    std::string Text() const;
    int BarHeight(unsigned sector, int extent) const;
};
}
