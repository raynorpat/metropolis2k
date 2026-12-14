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
enum class MilestoneProgressionStage { Complete, NeedsDecision, Failed };
class MilestoneContinuation
{
public:
    MilestoneContinuation()=default;
    MilestoneContinuation(const MilestoneContinuation&)=delete;
    MilestoneContinuation& operator=(const MilestoneContinuation&)=delete;
    MilestoneContinuation(MilestoneContinuation&&)=delete;
    MilestoneContinuation& operator=(MilestoneContinuation&&)=delete;
    MilestoneProgressionStage Stage() const { return stage_; }
    const MilestoneEffects& Effects() const { return effects_; }
private:
    friend bool BeginMilestoneProgression(SimulationState&,const NoticeInsertionInputs&,MilestoneContinuation&,std::string&);
    friend bool ResumeMilestoneProgression(CityModel&,SimulationState&,Random&,std::uint32_t,MilestoneContinuation&,std::string&);
    bool Finish(SimulationState& state,std::string& error);
    MilestoneProgressionStage stage_=MilestoneProgressionStage::Complete;
    MilestoneEffects effects_;
    SimulationState* owner_=nullptr; // Pending state must remain at a stable address.
};
// Private-candidate operations for a suspended enclosing transaction. Begin
// stops immediately before0040F806, after index/notice/menu changes. Resume
// consumes that noncopyable continuation once. The candidate state must stay
// at the same address until resolution. Neither publishes requests. On failure the
// enclosing owner must discard the candidate, including partial work/effects.
bool BeginMilestoneProgression(SimulationState& state,
    const NoticeInsertionInputs& notices,MilestoneContinuation& work,std::string& error);
bool ResumeMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,MilestoneContinuation& work,std::string& error);
// Native0040EE54..0040EEF9, including reached notice/setter/special-area/refresh
// work. answer is the explicitly resolved initial special-area dialog value;
// only a reached new-index4 branch consumes it. Does not choose/show the offer
// or run the scenario/bankruptcy tail. Supported table indices0..10; malformed
// signed indices reject without access. City/state/RNG/effects commit together.
bool UpdateMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,MilestoneEffects& effects,std::string& error);
}
