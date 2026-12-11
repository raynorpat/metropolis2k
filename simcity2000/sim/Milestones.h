#pragma once
#include "sim/Notices.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
enum class MilestoneEffectKind : std::uint8_t { Cursor,NewspaperMenu,Selection21,Mark5,Menu,Message,Center };
struct MilestoneEvent
{
    MilestoneEffectKind kind=MilestoneEffectKind::Cursor;
    std::int16_t first=0,second=0;
    std::uint32_t mask5=0;
    std::uint16_t milestone=0;
};
struct MilestoneEffects
{
    std::array<MilestoneEvent,10> events{};
    unsigned count=0;
    std::optional<std::uint16_t> oldIndex;
};
// Native0040EE54..0040EEF9, including reached notice/setter/special-area/refresh
// work. answer is the explicitly resolved initial special-area dialog value;
// only a reached new-index4 branch consumes it. Does not choose/show the offer
// or run the scenario/bankruptcy tail. Supported table indices0..10; malformed
// signed indices reject without access. City/state/RNG/effects commit together.
bool UpdateMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,MilestoneEffects& effects,std::string& error);
}
