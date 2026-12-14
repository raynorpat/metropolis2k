#pragma once
#include "sim/AnnualMicro.h"
// Existing native annual/finance captures have a pure Present adapter and
// snapshot at Wait. This test host consumes the real Present boundary first,
// then joins its ordered intents with the following sound/wait for that oracle.
// It is deliberately restricted to the captured ordinary plant lane.
inline const sc2k::sim::AnnualMicroOperation* CapturedAnnual(const sc2k::sim::AnnualMicroOperation& w){return &w;}
template<class W> auto CapturedAnnual(const W& w){return w.Annual();}
template<class W> bool AdvanceCapturedPlant(W& work,const sc2k::sim::RemovalEnvironment& env,
    const sc2k::sim::RemovalResources& resources,sc2k::sim::OrdinaryRemovalStepEffects& effects,std::string& error){
    using namespace sc2k::sim;RemovalStepEffects first;
    if(!work.AdvancePlantRemoval(env,resources,first,error))return false;
    auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&first);
    if(!ordinary){error="Captured plant selected a different route";return false;}
    auto output=std::move(*ordinary);
    if(output.frame){
        if(CapturedAnnual(work)->PendingPlant()->Stage()!=RemovalStage::Presenting){error="Missing actual Present boundary";return false;}
        // This capture's actual presentation adapter has no numeric callback edits.
        if(!work.ResumePlantAfterPresent(error))return false;
        RemovalStepEffects after;if(!work.AdvancePlantRemoval(env,resources,after,error))return false;
        const auto* wait=std::get_if<OrdinaryRemovalStepEffects>(&after);
        if(!wait||CapturedAnnual(work)->PendingPlant()->Stage()!=RemovalStage::Waiting){error="Missing actual Wait boundary";return false;}
        for(const auto& event:wait->events){
            if(event.kind==OrdinaryRemovalEventKind::Sound)output.frame->events.push_back({RemovalExplosionEventKind::Sound,event.value,{}});
            else if(event.kind==OrdinaryRemovalEventKind::Wait)output.frame->events.push_back({RemovalExplosionEventKind::Wait,event.value,{}});
            else {error="Unexpected work before captured plant wait";return false;}
        }
    }
    effects=std::move(output);return true;
}
