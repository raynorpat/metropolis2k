#pragma once
#include "sim/Phase0CallbackDriver.h"
#include "tools/HeadlessRemovalConsumer.h"
namespace sc2k::tools {
// Logical UI policy: no window, raster, message pumping or callback RNG draws.
// Own exactly one host per exclusive driver; operation IDs are Session-local.
// The host must outlive that driver and must never be shared between Sessions.
// Environment inputs are explicit owned values; this is not a desktop default.
// Logical intent consumption never establishes desktop paint or timer parity.
class HeadlessSimulationHost : public sim::Phase0CallbackHost {
public:
    explicit HeadlessSimulationHost(sim::SimulationEnvironment environment,std::size_t traceLimit=1024);
    void SetSoundSink(HeadlessRemovalConsumer::SoundSink sink) {
        sound_=sink;
        removal_.SetSoundSink(sink);
    }
    const HeadlessRemovalConsumer& RemovalEffects()const{return removal_;}
    sim::SimulationEnvironment Environment(const sim::SimulationSession&) override;
    bool Handle(sim::SimulationSession&,const sim::PendingPhase0Call&,std::string&) override;
    bool HandleGrowth(sim::SimulationSession&,const sim::PendingGrowthCall&,std::string&) override;
    // Consume once after the caller counts a completed tick; no numeric replay.
    bool ConsumeCommitted(const sim::AdvanceResult&,std::string&);
    void ReleaseOperation(std::uint64_t) noexcept override;
private:
    const sim::SimulationEnvironment environment_;
    HeadlessRemovalConsumer::SoundSink sound_=nullptr;
    HeadlessRemovalConsumer removal_;
    struct Newspaper {std::uint64_t operation;bool shown=false;};
    std::optional<Newspaper> newspaper_;
};
}
