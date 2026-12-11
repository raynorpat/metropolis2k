#include "sim/Milestones.h"
#include "sim/SpecialArea.h"
#include "sim/Availability.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
void Event(const SimulationState& state,MilestoneEffects& effects,MilestoneEffectKind kind,int first=0,int second=0)
{
    effects.events[effects.count++]={kind,static_cast<std::int16_t>(first),static_cast<std::int16_t>(second),
                                   state.availability.masks[5],state.controls.milestoneIndex};
}
}
bool MilestoneContinuation::Finish(SimulationState& state,std::string& error)
{
    const auto before=state.availability.masks[5];AvailabilityRefreshEffects refresh;
    if(!RefreshAvailability(state,OriginalAvailabilityMasks(),refresh,error))return false;
    if(refresh.markToolbarItem5){Event(state,effects_,MilestoneEffectKind::Mark5);effects_.events[effects_.count-1].mask5=before;}
    for(unsigned i=0;i<refresh.menuRefreshCount;++i)Event(state,effects_,MilestoneEffectKind::Menu);
    Event(state,effects_,MilestoneEffectKind::NewspaperMenu);Event(state,effects_,MilestoneEffectKind::Cursor,0);
    stage_=MilestoneProgressionStage::Complete;error.clear();return true;
}
bool BeginMilestoneProgression(SimulationState& state,
    const NoticeInsertionInputs& notices,MilestoneContinuation& work,std::string& error)
{
    if(work.stage_==MilestoneProgressionStage::NeedsDecision){error="Milestone progression is already awaiting a decision";return false;}
    work.effects_={};work.stage_=MilestoneProgressionStage::Failed;work.owner_=&state;
    const auto tables=OriginalMilestoneThresholds();
    if(!tables){error="Original milestone thresholds are unavailable";return false;}
    const auto raw=state.controls.milestoneIndex;const int index=raw<32768u?int(raw):int(raw)-65536;
    if(index<0||static_cast<unsigned>(index)>=tables->size()){
        error="Milestone index is outside the verified original interval";return false;
    }
    const auto threshold=(*tables)[static_cast<unsigned>(index)];
    if(threshold==0||threshold>=state.census.population){work.stage_=MilestoneProgressionStage::Complete;error.clear();return true;}
    work.effects_.oldIndex=raw;Event(state,work.effects_,MilestoneEffectKind::Cursor,24);
    ++state.controls.milestoneIndex;
    if(!InsertNotice(state.messages,notices,3,static_cast<std::uint8_t>(raw),error))return false;
    Event(state,work.effects_,MilestoneEffectKind::NewspaperMenu);
    const auto current=state.controls.milestoneIndex;
    if(current==4){work.stage_=MilestoneProgressionStage::NeedsDecision;error.clear();return true;}
    if(current<4||current==5){
        const auto setter=SetAvailabilityFeature(state,static_cast<std::int16_t>(current==5?3:current-1),1);
        for(unsigned i=0;i<setter.count;++i){const auto& request=setter.events[i];
            const auto kind=request.kind==AvailabilitySetterEffectKind::Mark5?MilestoneEffectKind::Mark5:
                request.kind==AvailabilitySetterEffectKind::Menu?MilestoneEffectKind::Menu:MilestoneEffectKind::Selection21;
            Event(state,work.effects_,kind);work.effects_.events[work.effects_.count-1].mask5=request.mask5;
        }
    }
    return work.Finish(state,error);
}
bool ResumeMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,MilestoneContinuation& work,std::string& error)
{
    if(work.stage_!=MilestoneProgressionStage::NeedsDecision||work.owner_!=&state){error="Milestone progression is not awaiting a decision";return false;}
    // A failed continuation is consumed too: the enclosing transaction must
    // discard it, never retry reservation work on partially changed owners.
    work.stage_=MilestoneProgressionStage::Failed;
    SpecialAreaEffects special;
    if(!ResolveSpecialAreaOffer(city,state,random,answer,special,error))return false;
    for(unsigned i=0;i<special.count;++i){const auto& request=special.items[i];
        Event(state,work.effects_,request.kind==SpecialAreaEffectKind::Message?MilestoneEffectKind::Message:MilestoneEffectKind::Center,
              request.first,request.second);
    }
    return work.Finish(state,error);
}
bool UpdateMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,MilestoneEffects& effects,std::string& error)
{
    const auto tables=OriginalMilestoneThresholds();
    if(!tables){error="Original milestone thresholds are unavailable";return false;}
    const auto raw=state.controls.milestoneIndex;const int index=raw<32768u?int(raw):int(raw)-65536;
    if(index<0||static_cast<unsigned>(index)>=tables->size()){error="Milestone index is outside the verified original interval";return false;}
    const auto threshold=(*tables)[static_cast<unsigned>(index)];
    if(threshold==0||threshold>=state.census.population){effects={};error.clear();return true;}
    auto candidate=std::make_unique<CityModel>(city);auto metadata=std::make_unique<SimulationState>(state);Random next(random.State());
    MilestoneContinuation work;
    if(!BeginMilestoneProgression(*metadata,notices,work,error))return false;
    if(work.Stage()==MilestoneProgressionStage::NeedsDecision&&!ResumeMilestoneProgression(*candidate,*metadata,next,answer,work,error))return false;
    city=std::move(*candidate);state=std::move(*metadata);random=next;effects=work.Effects();error.clear();return true;
}
}
